/*! \file
 *  \brief     Implementation of the ReservoirModule class, documented in ReservoirModule.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */

#include "ReservoirModule.h"
#include "../Components/DHTSensor.h"
#include "../Components/Sound.h"
#include "../Components/PHSensor.h"
#include "../Components/TDSSensor.h"
#include "../Components/WaterTempSensor.h"
#include "../Components/WeightSensor.h"

// Variables used during wireless communication
static uint8_t NextSequenceID = ReservoirMessages::ReservoirModuleResponse1;                                              ///< SequenceID of the response loaded into the ACK buffer (sent in reply to the next command)
static struct ReservoirModuleResponse ReservoirModuleResponse1ToSend = {ReservoirMessages::ReservoirModuleResponse1};    ///< Module response
static struct ReservoirResponse ReservoirResponse1ToSend = {ReservoirMessages::ReservoirResponse1};                      ///< Sensor readings and confirmations
static struct ReservoirCommonTemplate ReservoirResetToSend = {ReservoirMessages::ReservoirReset};                        ///< Special response signaling the end of a message exchange to the Transmitter

ReservoirModule::ReservoirModule(const __FlashStringHelper *Name, Settings::ReservoirModuleSettings *DefaultSettings) : Common(Name), Module(Name)
{
  SerialReportDate = &DefaultSettings->SerialReportDate;
  SerialReportMemory = &DefaultSettings->SerialReportMemory;
  SerialReportJSONFriendly = &DefaultSettings->SerialReportJSONFriendly;
  SerialReportJSON = &DefaultSettings->SerialReportJSON;
  SerialReportWireless = &DefaultSettings->SerialReportWireless;
  logToSerials(F(""), true, 0);                                   // Line break
  Sound1 = new Sound(F("Sound1"), this, &ModuleSettings->Sound1); // Passing ModuleSettings members as references: Changes update the in-memory settings and are saved only when saveSettings() is called. The Sound constructor also sets SoundFeedback, used by the child objects
  DHT1 = new DHTSensor(F("DHT1"), this, &ModuleSettings->DHT1);
  WTemp1 = new WaterTempSensor(F("WTemp1"), this, &ModuleSettings->WTemp1);
  PHSen1 = new PHSensor(F("PHSen1"), this, &ModuleSettings->PHSen1);
  TDS1 = new TDSSensor(F("TDS1"), this, &ModuleSettings->TDS1, WTemp1); // Passing the water temperature sensor: the TDS reading is compensated for the water temperature
  WeightWR = new WeightSensor(F("WeightWR"), this, &ModuleSettings->WeightWR);
  Weight1 = new WeightSensor(F("Weight1"), this, &ModuleSettings->Weight1);
  addToRefreshQueue_Sec(this);
  addToRefreshQueue_FiveSec(this);
  logToSerials(Name, false, 0);
  logToSerials(F("refreshing"), true, 1);
  run1min(); // Refresh every component subscribed to the one-minute queue
  run1sec();
  run5sec();
  logToSerials(F("ReservoirModule initialized"), true, 0);
}

void ReservoirModule::refresh_Sec()
{
  if (NextSequenceID != ReservoirMessages::ReservoirModuleResponse1 && millis() - LastMessageReceived >= WirelessMessageTimeout)
  { // If there is a package exchange in progress, but a followup command was not received within the timeout
    if (Debug)
    {
      logToSerials(F("Message timeout"), true, 0);
    }
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    updateAckData(ReservoirMessages::ReservoirModuleResponse1);
  }
}

void ReservoirModule::refresh_FiveSec()
{
  runReport();
  updateResponse();
}

void ReservoirModule::updateResponse()
{ // Updates the response sent to the Main module
  ReservoirResponse1ToSend.PH = PHSen1->getPH();
  ReservoirResponse1ToSend.TDS = TDS1->getTDS();
  ReservoirResponse1ToSend.Weight = Weight1->getWeight();
  ReservoirResponse1ToSend.WeightWR = WeightWR->getWeight();
  ReservoirResponse1ToSend.WaterTemperature = WTemp1->getTemp();
  ReservoirResponse1ToSend.AirTemperature = DHT1->getTemp();
  ReservoirResponse1ToSend.Humidity = DHT1->getHumidity();
}

bool ReservoirModule::processCommand(void *ReceivedCommand)
{
  ReservoirMessages ReceivedSequenceID = ((ReservoirCommonTemplate *)ReceivedCommand)->SequenceID;
  LastMessageReceived = millis();                                              // Store current time
  bool LogWireless = SerialReportWireless != nullptr && *SerialReportWireless; // SerialReportWireless is a pointer to the setting: check the setting, not the pointer
  if (LogWireless)
  {
    logToSerials(F("Received:"), false, 1);
    logToSerials(toText_reservoirSequenceID(ReceivedSequenceID), false, 1);
    logToSerials(F("; Sent:"), false, 1);
    logToSerials(toText_reservoirSequenceID(NextSequenceID), false, 1); // This is the pre-buffered response that was instantly sent when a command was received
    logToSerials(F("; Data:"), false, 1);
  }
  bool LastMessageReached = ReceivedSequenceID == ReservoirMessages::ReservoirCommand1 && NextSequenceID == ReservoirMessages::ReservoirResponse1; // Last real command-response exchange reached

  switch (ReceivedSequenceID)
  {
  case ReservoirMessages::ReservoirModuleCommand1:
  {
    const ReservoirModuleCommand *Command = (const ReservoirModuleCommand *)ReceivedCommand;
    updateAckData(ReservoirMessages::ReservoirResponse1); // update the next Message that will be copied to the buffer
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
  case ReservoirMessages::ReservoirCommand1:
  {
    const ReservoirCommand *Command = (const ReservoirCommand *)ReceivedCommand;
    updateAckData(ReservoirMessages::ReservoirModuleResponse1); // update the next Message that will be copied to the buffer
    if (LogWireless)
      logCommand(Command);
    // Request flags stay true in the Command until the Main module sees the Confirm flag in a response.
    // A confirmed request is not executed again: the Confirm flag is set when the request is executed and cleared at the next command
    if (Command->TareWeight && !ReservoirResponse1ToSend.ConfirmTareWeight)
    {
      Weight1->tareRequest();
      ReservoirResponse1ToSend.ConfirmTareWeight = true;
    }
    else
    {
      ReservoirResponse1ToSend.ConfirmTareWeight = false;
    }
    if (Command->TareWeightWR && !ReservoirResponse1ToSend.ConfirmTareWeightWR)
    {
      WeightWR->tareRequest();
      ReservoirResponse1ToSend.ConfirmTareWeightWR = true;
    }
    else
    {
      ReservoirResponse1ToSend.ConfirmTareWeightWR = false;
    }
    break;
  }
  case ReservoirMessages::ReservoirReset:                       // Used to get all Responses that do not have a corresponding Command
    Wireless.flush_tx();                                        // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx();                                        // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    updateAckData(ReservoirMessages::ReservoirModuleResponse1); // Load the first response for the next message exchange
    if (LogWireless)
    {
      logToSerials(F("-"), true, 1);
    }
    break;
  default:
    if (LogWireless)
    {
      logToSerials(F("SequenceID unknown"), true, 1);
    }
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx(); // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    break;
  }
  // saveSettings(ModuleSettings); // Store changes in EEPROM when explicitly requested
  return LastMessageReached;
}

void ReservoirModule::logModuleCommand(const ReservoirModuleCommand *Command)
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

void ReservoirModule::logCommand(const ReservoirCommand *Command)
{
  logToSerials(toText(Command->TareWeight), false, 1);
  logToSerials(toText(Command->TareWeightWR), true, 1);
}

void ReservoirModule::updateAckData(ReservoirMessages NewSequenceID)
{
  NextSequenceID = NewSequenceID; // update the next Message that will be copied to the buffer

  switch (NextSequenceID) // based on the NextSequenceID load the next response into the Acknowledgement buffer
  {
  case ReservoirMessages::ReservoirModuleResponse1:
    Wireless.writeAckPayload(1, &ReservoirModuleResponse1ToSend, sizeof(ReservoirModuleResponse1ToSend));
    break;
  case ReservoirMessages::ReservoirResponse1:
    Wireless.writeAckPayload(1, &ReservoirResponse1ToSend, sizeof(ReservoirResponse1ToSend));
    break;
  case ReservoirMessages::ReservoirReset: // ReservoirReset should always be the last element in the enum: Signals to stop the message exchange
    Wireless.writeAckPayload(1, &ReservoirResetToSend, sizeof(ReservoirResetToSend));
    break;
  default:
    Wireless.writeAckPayload(1, &ReservoirModuleResponse1ToSend, sizeof(ReservoirModuleResponse1ToSend)); // load the first Response into the buffer
    break;
  }
}
