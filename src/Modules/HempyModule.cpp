/*! \file
 *  \brief     Implementation of the HempyModule class, documented in HempyModule.h
 *  \details   Supports monitoring two Hempy buckets.
 *             Runs autonomously on an Arduino Nano RF and communicates wirelessly with the main module
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "HempyModule.h"
#include "../Components/Sound.h"
#include "../Components/WeightSensor.h"
#include "../Components/WaterPump.h"
#include "../Components/HempyBucket.h"

// Variables used during wireless communication
static uint8_t NextSequenceID = HempyMessages::HempyModuleResponse1;                                     ///< SequenceID of the response loaded into the ACK buffer (sent in reply to the next command)
static struct HempyModuleResponse HempyModuleResponse1ToSend = {HempyMessages::HempyModuleResponse1};    ///< Module response
static struct HempyBucketResponse1 HempyBucket1Response1ToSend = {HempyMessages::HempyBucket1Response1}; ///< Bucket 1 response: state, confirmations and weights
static struct HempyBucketResponse2 HempyBucket1Response2ToSend = {HempyMessages::HempyBucket1Response2}; ///< Bucket 1 second response, nothing extra to report
static struct HempyBucketResponse1 HempyBucket2Response1ToSend = {HempyMessages::HempyBucket2Response1}; ///< Bucket 2 response: state, confirmations and weights
static struct HempyBucketResponse2 HempyBucket2Response2ToSend = {HempyMessages::HempyBucket2Response2}; ///< Bucket 2 second response, nothing extra to report
static struct HempyCommonTemplate HempyResetToSend = {HempyMessages::HempyReset};                        ///< Special response signaling the end of a message exchange to the Transmitter

HempyModule::HempyModule(const __FlashStringHelper *Name, Settings::HempyModuleSettings &DefaultSettings) : Common(Name), Module(Name)
{
  SerialReportDate = &DefaultSettings.SerialReportDate;
  SerialReportMemory = &DefaultSettings.SerialReportMemory;
  SerialReportJSONFriendly = &DefaultSettings.SerialReportJSONFriendly;
  SerialReportJSON = &DefaultSettings.SerialReportJSON;
  SerialReportWireless = &DefaultSettings.SerialReportWireless;
  logToSerials(F(""), true, 0);                                   // line break
  Sound1 = new Sound(F("Sound1"), this, &ModuleSettings->Sound1); // Passing ModuleSettings members as references: Changes get written back to ModuleSettings and saved to EEPROM. The Sound constructor also sets SoundFeedback, used by the child objects
  WeightB1 = new WeightSensor(F("WeightB1"), this, &ModuleSettings->WeightB1);
  WeightB2 = new WeightSensor(F("WeightB2"), this, &ModuleSettings->WeightB2);
  Pump1 = new WaterPump(F("Pump1"), this, &ModuleSettings->HempyPump1);
  Pump2 = new WaterPump(F("Pump2"), this, &ModuleSettings->HempyPump2);
  Bucket1 = new HempyBucket(F("Bucket1"), this, ModuleSettings->Bucket1, *WeightB1, *Pump1);
  Bucket2 = new HempyBucket(F("Bucket2"), this, ModuleSettings->Bucket2, *WeightB2, *Pump2);
  addToRefreshQueue_Sec(this);
  addToRefreshQueue_FiveSec(this);
  logToSerials(F("Refreshing"), true, 0);
  run1min(); // Refresh every component once and report their status
  run1sec();
  run5sec();
  logToSerials(F("HempyModule initialized"), true, 0);
}

void HempyModule::refresh_Sec()
{
  if (NextSequenceID != HempyMessages::HempyModuleResponse1 && millis() - LastMessageReceived >= WirelessMessageTimeout)
  {                      // If there is a package exchange in progress, but a followup command was not received within the timeout
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    updateAckData(HempyMessages::HempyModuleResponse1);
  }
}

void HempyModule::refresh_FiveSec()
{
  runReport();
  updateResponse();
}

void HempyModule::updateResponse()
{
  HempyModuleResponse1ToSend.Status = true;
  HempyBucket1Response1ToSend.HempyState = Bucket1->getState();
  HempyBucket1Response1ToSend.PumpState = Pump1->getState();
  HempyBucket1Response1ToSend.WeightB = WeightB1->getWeight();
  HempyBucket1Response1ToSend.DryWeight = Bucket1->getDryWeight();
  HempyBucket1Response1ToSend.WetWeight = Bucket1->getWetWeight();
  HempyBucket2Response1ToSend.HempyState = Bucket2->getState();
  HempyBucket2Response1ToSend.PumpState = Pump2->getState();
  HempyBucket2Response1ToSend.WeightB = WeightB2->getWeight();
  HempyBucket2Response1ToSend.DryWeight = Bucket2->getDryWeight();
  HempyBucket2Response1ToSend.WetWeight = Bucket2->getWetWeight();
}

bool HempyModule::processCommand(void *ReceivedCommand)
{
  HempyMessages ReceivedSequenceID = ((HempyCommonTemplate *)ReceivedCommand)->SequenceID;
  LastMessageReceived = millis();                                              // Store current time
  bool LogWireless = SerialReportWireless != nullptr && *SerialReportWireless; // SerialReportWireless is a pointer to the setting: check the setting, not the pointer
  if (LogWireless)
  {
    logToSerials(F("Received:"), false, 1);
    logToSerials(toText_hempySequenceID(ReceivedSequenceID), false, 1);
    logToSerials(F("; Sent:"), false, 1);
    logToSerials(toText_hempySequenceID(NextSequenceID), false, 1); // This is the pre-buffered response that was instantly sent when a command was received
    logToSerials(F("; Data:"), false, 1);
  }
  bool LastMessageReached = ReceivedSequenceID == HempyMessages::HempyBucket2Command2 && NextSequenceID == HempyMessages::HempyBucket2Response2; // Last real command-response exchange reached

  switch (ReceivedSequenceID)
  {
  case HempyMessages::HempyModuleCommand1:
  {
    const HempyModuleCommand *Command = (const HempyModuleCommand *)ReceivedCommand;
    updateAckData(HempyMessages::HempyBucket1Response1); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logModuleCommand(Command);
    setDebug(Command->Debug);
    setMetric(Command->Metric);
    *SerialReportDate = Command->SerialReportDate;
    *SerialReportMemory = Command->SerialReportMemory;
    *SerialReportJSONFriendly = Command->SerialReportJSONFriendly;
    *SerialReportJSON = Command->SerialReportJSON;
    *SerialReportWireless = Command->SerialReportWireless;
    break;
  }
  case HempyMessages::HempyBucket1Command1:
    updateAckData(HempyMessages::HempyBucket1Response2); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logBucketCommand1((HempyBucketCommand1 *)ReceivedCommand);
    processBucketCommand1((HempyBucketCommand1 *)ReceivedCommand, Bucket1, WeightB1, Pump1, HempyBucket1Response1ToSend);
    break;
  case HempyMessages::HempyBucket1Command2:
    updateAckData(HempyMessages::HempyBucket2Response1); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logBucketCommand2((HempyBucketCommand2 *)ReceivedCommand);
    processBucketCommand2((HempyBucketCommand2 *)ReceivedCommand, Bucket1);
    break;
  case HempyMessages::HempyBucket2Command1:
    updateAckData(HempyMessages::HempyBucket2Response2); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logBucketCommand1((HempyBucketCommand1 *)ReceivedCommand);
    processBucketCommand1((HempyBucketCommand1 *)ReceivedCommand, Bucket2, WeightB2, Pump2, HempyBucket2Response1ToSend);
    break;
  case HempyMessages::HempyBucket2Command2:
    updateAckData(HempyMessages::HempyModuleResponse1); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logBucketCommand2((HempyBucketCommand2 *)ReceivedCommand);
    processBucketCommand2((HempyBucketCommand2 *)ReceivedCommand, Bucket2);
    break;
  case HempyMessages::HempyReset:                       // Used to get all Responses that do not have a corresponding Command
    Wireless.flush_tx();                                // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx();                                // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    updateAckData(HempyMessages::HempyModuleResponse1); // Load the first response for the next message exchange
    if (LogWireless)
    {
      logToSerials(F("-"), true, 1);
    }
    break;
  default:
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx(); // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    break;
  }
  // saveSettings(ModuleSettings); // Store changes in EEPROM
  return LastMessageReached;
}

void HempyModule::processBucketCommand1(const HempyBucketCommand1 *Command, HempyBucket *Bucket, WeightSensor *Weight, WaterPump *Pump, HempyBucketResponse1 &Response)
{
  // Request flags stay true in the Command until the Main module sees the Confirm flag in a response.
  // A confirmed request is not executed again: the Confirm flag is set when the request is executed and cleared at the next command
  if (Command->Disable)
  {
    Bucket->disable();
  }
  Response.ConfirmDisable = Bucket->getState() == HempyStates::DISABLED;
  if (Command->StartWatering && !Response.ConfirmStartWatering)
  {
    Bucket->startWatering();
    Response.ConfirmStartWatering = true;
  }
  else
  {
    Response.ConfirmStartWatering = false;
  }
  if (Command->StopWatering && !Response.ConfirmStopWatering)
  {
    Bucket->stopWatering();
    Response.ConfirmStopWatering = true;
  }
  else
  {
    Response.ConfirmStopWatering = false;
  }
  if (Command->TareWeightB && !Response.ConfirmTareWeightB)
  {
    Weight->tareRequest();
    Response.ConfirmTareWeightB = true;
  }
  else
  {
    Response.ConfirmTareWeightB = false;
  }
  if (Command->TareWeightDW && !Response.ConfirmTareWeightDW)
  {
    Bucket->tareDryWetWeight();
    Response.ConfirmTareWeightDW = true;
  }
  else
  {
    Response.ConfirmTareWeightDW = false;
  }
  Pump->setSpeed(Command->PumpSpeed);
  Pump->setTimeOut(Command->PumpTimeOut);
  Bucket->setDrainWaitTime(Command->DrainWaitTime);
}

void HempyModule::processBucketCommand2(const HempyBucketCommand2 *Command, HempyBucket *Bucket)
{
  Bucket->setStartWeight(Command->StartWeight);
  Bucket->setWateringIncrement(Command->WateringIncrement);
  Bucket->setEvaporationTarget(Command->EvaporationTarget);
  Bucket->setDrainTargetWeight(Command->DrainTargetWeight);
  Bucket->setMaxWeight(Command->MaxWeight);
}

void HempyModule::logModuleCommand(const HempyModuleCommand *Command)
{
  logToSerials(toText(Command->Time), false, 1); // Every value is converted and logged before the next conversion overwrites ShortMessage
  logToSerials(toText(Command->Debug), false, 1);
  logToSerials(toText(Command->Metric), false, 1);
  logToSerials(toText(Command->SerialReportDate), false, 1);
  logToSerials(toText(Command->SerialReportMemory), false, 1);
  logToSerials(toText(Command->SerialReportJSONFriendly), false, 1);
  logToSerials(toText(Command->SerialReportJSON), false, 1);
  logToSerials(toText(Command->SerialReportWireless), true, 1);
}

void HempyModule::logBucketCommand1(const HempyBucketCommand1 *Command)
{
  logToSerials(toText(Command->Disable), false, 1);
  logToSerials(toText(Command->StartWatering), false, 1);
  logToSerials(toText(Command->StopWatering), false, 1);
  logToSerials(toText(Command->TareWeightB), false, 1);
  logToSerials(toText(Command->TareWeightDW), false, 1);
  logToSerials(toText(Command->PumpSpeed), false, 1);
  logToSerials(toText(Command->PumpTimeOut), false, 1);
  logToSerials(toText(Command->DrainWaitTime), true, 1);
}

void HempyModule::logBucketCommand2(const HempyBucketCommand2 *Command)
{
  logToSerials(toText(Command->StartWeight), false, 1);
  logToSerials(toText(Command->WateringIncrement), false, 1);
  logToSerials(toText(Command->EvaporationTarget), false, 1);
  logToSerials(toText(Command->DrainTargetWeight), false, 1);
  logToSerials(toText(Command->MaxWeight), true, 1);
}

void HempyModule::updateAckData(HempyMessages NewSequenceID)
{
  NextSequenceID = NewSequenceID; // update the next Message that will be copied to the buffer

  switch (NextSequenceID) // based on the NextSeqenceID load the next response into the Acknowledgement buffer
  {
  case HempyMessages::HempyModuleResponse1:
    Wireless.writeAckPayload(1, &HempyModuleResponse1ToSend, sizeof(HempyModuleResponse1ToSend));
    break;
  case HempyMessages::HempyBucket1Response1:
    Wireless.writeAckPayload(1, &HempyBucket1Response1ToSend, sizeof(HempyBucket1Response1ToSend));
    break;
  case HempyMessages::HempyBucket1Response2:
    Wireless.writeAckPayload(1, &HempyBucket1Response2ToSend, sizeof(HempyBucket1Response2ToSend));
    break;
  case HempyMessages::HempyBucket2Response1:
    Wireless.writeAckPayload(1, &HempyBucket2Response1ToSend, sizeof(HempyBucket2Response1ToSend));
    break;
  case HempyMessages::HempyBucket2Response2:
    Wireless.writeAckPayload(1, &HempyBucket2Response2ToSend, sizeof(HempyBucket2Response2ToSend));
    break;
  case HempyMessages::HempyReset: // HempyReset should always be the last element in the enum: Signals to stop the message exchange
    Wireless.flush_tx();          // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.writeAckPayload(1, &HempyResetToSend, sizeof(HempyResetToSend));
    break;
  default:
    Wireless.writeAckPayload(1, &HempyModuleResponse1ToSend, sizeof(HempyModuleResponse1ToSend)); // load the first Response into the buffer
    break;
  }
}
