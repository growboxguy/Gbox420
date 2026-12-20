/*! \file
 *  \brief     Implementation of the AeroModule class, documented in AeroModule.h
 *  \details   Supports monitoring an Aeroponics tote - With a pressure tank.
 *             Runs autonomously on an Arduino Nano RF and communicates wirelessly with the main module
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "AeroModule.h"
#include "../Components/Sound.h"
#include "../Components/PressureSensor.h"
#include "../Components/PressurePump.h"
#include "../Components/Aeroponics.h"
#include "../Components/WeightSensor.h"

// Variables used during wireless communication
static uint8_t NextSequenceID = AeroMessages::AeroModuleResponse1;                                    ///< SequenceID of the response loaded into the ACK buffer (sent in reply to the next command)
static struct AeroModuleResponse AeroModule1ResponseToSend = {AeroMessages::AeroModuleResponse1};    ///< Module response
static struct AeroResponse_P1 Aero1Response1ToSend = {AeroMessages::AeroResponse1};                  ///< First response: state, sensor readings and confirmations
static struct AeroResponse_P2 Aero1Response2ToSend = {AeroMessages::AeroResponse2};                  ///< Second response: confirmations
static struct AeroCommonTemplate AeroResetToSend = {AeroMessages::AeroReset};                        ///< Special response signaling the end of a message exchange to the Transmitter

AeroModule::AeroModule(const __FlashStringHelper *Name, Settings::AeroponicsModuleSettings *DefaultSettings) : Common(Name), Module(Name)
{
  SerialReportDate = &DefaultSettings->SerialReportDate;
  SerialReportMemory = &DefaultSettings->SerialReportMemory;
  SerialReportJSONFriendly = &DefaultSettings->SerialReportJSONFriendly;
  SerialReportJSON = &DefaultSettings->SerialReportJSON;
  SerialReportWireless = &DefaultSettings->SerialReportWireless;
  logToSerials(F(""), true, 0);                                   // Line break
  Sound1 = new Sound(F("Sound1"), this, &ModuleSettings->Sound1); // Passing ModuleSettings members as references: Changes get written back to ModuleSettings and saved to EEPROM. The Sound constructor also sets SoundFeedback, used by the child objects
  Pres1 = new PressureSensor(F("Pres1"), this, &ModuleSettings->Pres1);
  Pump1 = new PressurePump(F("Pump1"), this, &ModuleSettings->AeroPump1);
  Weight1 = new WeightSensor(F("Weight1"), this, &ModuleSettings->Weight1);
  Aero1 = new Aeroponics(F("Aero1"), this, &ModuleSettings->Aero1, Pump1, Pres1); // Use this with a pressure tank
  Aero1Response1ToSend.PressureTankPresent = true;

  addToRefreshQueue_Sec(this);
  addToRefreshQueue_FiveSec(this);
  logToSerials(Name, false, 0);
  logToSerials(F("refreshing"), true, 1);
  run1min(); // Refresh every component once and report their status
  run1sec();
  run5sec();
  logToSerials(F("AeroModule initialized"), true, 0);
}

void AeroModule::refresh_Sec()
{
  if (NextSequenceID != AeroMessages::AeroModuleResponse1 && millis() - LastMessageReceived >= WirelessMessageTimeout)
  { // If there is a package exchange in progress, but a followup command was not received within the timeout
    if (Debug)
    {
      logToSerials(F("Message timeout"), true, 0);
    }
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    updateAckData(AeroMessages::AeroModuleResponse1);
  }
}

void AeroModule::refresh_FiveSec()
{
  runReport();
  updateResponse();
}

void AeroModule::processTimeCriticalStuff()
{
  Aero1->processTimeCriticalStuff();
}

bool AeroModule::processCommand(void *ReceivedCommand)
{
  AeroMessages ReceivedSequenceID = ((AeroCommonTemplate *)ReceivedCommand)->SequenceID;
  LastMessageReceived = millis();                                              // Store current time
  if (*SerialReportWireless)
  {
    logToSerials(F("Received:"), false, 1);
    logToSerials(toText_aeroSequenceID(ReceivedSequenceID), false, 1);
    logToSerials(F("; Sent:"), false, 1);
    logToSerials(toText_aeroSequenceID(NextSequenceID), false, 1); // This is the pre-buffered response that was instantly sent when a command was received
    logToSerials(F("; Data:"), false, 1);
  }
  bool LastMessageReached = ReceivedSequenceID == AeroMessages::AeroCommand2 && NextSequenceID == AeroMessages::AeroResponse2; // Last real command-response exchange reached

  // Request flags stay true in the Command until the Main module sees the Confirm flag in a response.
  // A confirmed request is not executed again: the Confirm flag is set when the request is executed and cleared at the next command
  switch (ReceivedSequenceID)
  {
  case AeroMessages::AeroModuleCommand1:
  {
    const AeroModuleCommand *Command = (const AeroModuleCommand *)ReceivedCommand;
    updateAckData(AeroMessages::AeroResponse1); // update the next Message that will be copied to the buffer
    if (*SerialReportWireless)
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
  case AeroMessages::AeroCommand1:
  {
    const AeroCommand_P1 *Command = (const AeroCommand_P1 *)ReceivedCommand;
    updateAckData(AeroMessages::AeroResponse2); // update the next Message that will be copied to the buffer
    if (*SerialReportWireless)
      logCommand1(Command);
    bool Run = Command->SprayEnabled && !Aero1Response1ToSend.ConfirmSprayEnabled;
    Aero1Response1ToSend.ConfirmSprayEnabled = Run;
    if (Run)
      Aero1->setSprayOnOff(true);
    Run = Command->SprayDisabled && !Aero1Response1ToSend.ConfirmSprayDisabled;
    Aero1Response1ToSend.ConfirmSprayDisabled = Run;
    if (Run)
      Aero1->setSprayOnOff(false);
    Run = Command->SprayNow && !Aero1Response1ToSend.ConfirmSprayNow;
    Aero1Response1ToSend.ConfirmSprayNow = Run;
    if (Run)
      Aero1->sprayNow(true);
    Run = Command->SprayOff && !Aero1Response1ToSend.ConfirmSprayOff;
    Aero1Response1ToSend.ConfirmSprayOff = Run;
    if (Run)
      Aero1->sprayOff();

    Aero1->setDayMode(Command->DayMode);
    Aero1->setDuration(Command->Duration);
    Aero1->setDayInterval(Command->DayInterval);
    Aero1->setNightInterval(Command->NightInterval);
    Aero1->setMinPressure(Command->MinPressure);
    Aero1->setMaxPressure(Command->MaxPressure);
    break;
  }
  case AeroMessages::AeroCommand2:
  {
    const AeroCommand_P2 *Command = (const AeroCommand_P2 *)ReceivedCommand;
    updateAckData(AeroMessages::AeroModuleResponse1); // update the next Message that will be copied to the buffer
    if (*SerialReportWireless)
      logCommand2(Command);
    bool Run = Command->MixReservoir && !Aero1Response2ToSend.ConfirmMixReservoir;
    Aero1Response2ToSend.ConfirmMixReservoir = Run;
    if (Run)
      Aero1->startMixing();
    Run = Command->RefillPressureTank && !Aero1Response2ToSend.ConfirmRefillPressureTank;
    Aero1Response2ToSend.ConfirmRefillPressureTank = Run;
    if (Run)
      Aero1->refillTank();
    Run = Command->DrainPressureTank && !Aero1Response2ToSend.ConfirmDrainPressureTank;
    Aero1Response2ToSend.ConfirmDrainPressureTank = Run;
    if (Run)
      Aero1->drainTank();
    Run = Command->TareWeight && !Aero1Response2ToSend.ConfirmTareWeight;
    Aero1Response2ToSend.ConfirmTareWeight = Run;
    if (Run)
      Weight1->tareRequest();
    Run = Command->PumpOn && !Aero1Response2ToSend.ConfirmPumpOn;
    Aero1Response2ToSend.ConfirmPumpOn = Run;
    if (Run)
      Aero1->refillTank(); // The pump is controlled by the Aeroponics logic: "pump on" refills the tank
    Run = Command->PumpOff && !Aero1Response2ToSend.ConfirmPumpOff;
    Aero1Response2ToSend.ConfirmPumpOff = Run;
    if (Run)
      Aero1->Pump->stopPump(true);
    Run = Command->PumpDisable && !Aero1Response2ToSend.ConfirmPumpDisable;
    Aero1Response2ToSend.ConfirmPumpDisable = Run;
    if (Run)
      Aero1->Pump->disablePump();

    Aero1->Pump->setSpeed(Command->PumpSpeed);
    Aero1->Pump->setTimeOut(Command->PumpTimeOut);
    Aero1->Pump->setPrimingTime(Command->PumpPrimingTime);
    break;
  }
  case AeroMessages::AeroReset:                       // Used to get all Responses that do not have a corresponding Command
    Wireless.flush_tx();                              // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx();                              // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    updateAckData(AeroMessages::AeroModuleResponse1); // Load the first response for the next message exchange
    break;
  default:
    if (*SerialReportWireless)
    {
      logToSerials(F("SequenceID unknown"), true, 1);
    }
    Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
    Wireless.flush_rx(); // Dump all previously received but unprocessed messages from the RX FIFO buffer (Max 3 are saved)
    break;
  }
  saveSettings(ModuleSettings); // Store changes in EEPROM
  return LastMessageReached;
}

void AeroModule::logModuleCommand(const AeroModuleCommand *Command)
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

void AeroModule::logCommand1(const AeroCommand_P1 *Command)
{
  logToSerials(toText(Command->SprayEnabled), false, 1);
  logToSerials(toText(Command->SprayDisabled), false, 1);
  logToSerials(toText(Command->SprayNow), false, 1);
  logToSerials(toText(Command->SprayOff), false, 1);
  logToSerials(toText(Command->DayMode), false, 1);
  logToSerials(toText(Command->Duration), false, 1);
  logToSerials(toText(Command->DayInterval), false, 1);
  logToSerials(toText(Command->NightInterval), false, 1);
  logToSerials(toText(Command->MinPressure), false, 1);
  logToSerials(toText(Command->MaxPressure), true, 1);
}

void AeroModule::logCommand2(const AeroCommand_P2 *Command)
{
  logToSerials(toText(Command->MixReservoir), false, 1);
  logToSerials(toText(Command->RefillPressureTank), false, 1);
  logToSerials(toText(Command->DrainPressureTank), false, 1);
  logToSerials(toText(Command->TareWeight), false, 1);
  logToSerials(toText(Command->PumpOn), false, 1);
  logToSerials(toText(Command->PumpOff), false, 1);
  logToSerials(toText(Command->PumpDisable), false, 1);
  logToSerials(toText(Command->PumpSpeed), false, 1);
  logToSerials(toText(Command->PumpTimeOut), false, 1);
  logToSerials(toText(Command->PumpPrimingTime), true, 1);
}

void AeroModule::updateResponse()
{
  Aero1Response1ToSend.AeroState = (int)Aero1->getState();
  Aero1Response1ToSend.SprayEnabled = Aero1->getSprayEnabled();
  Aero1Response1ToSend.Pressure = Aero1->FeedbackPressureSensor->getPressure();
  Aero1Response1ToSend.PumpState = Aero1->Pump->getState();
  Aero1Response1ToSend.LastSprayPressure = Aero1->getLastSprayPressure();
  Aero1Response1ToSend.Weight = Weight1->getWeight();
}

void AeroModule::updateAckData(AeroMessages NewSequenceID)
{
  NextSequenceID = NewSequenceID; // update the next Message that will be copied to the buffer

  switch (NextSequenceID) // based on the NextSeqenceID load the next response into the Acknowledgement buffer
  {
  case AeroMessages::AeroModuleResponse1:
    Wireless.writeAckPayload(1, &AeroModule1ResponseToSend, sizeof(AeroModule1ResponseToSend));
    break;
  case AeroMessages::AeroResponse1:
    Wireless.writeAckPayload(1, &Aero1Response1ToSend, sizeof(Aero1Response1ToSend));
    break;
  case AeroMessages::AeroResponse2:
    Wireless.writeAckPayload(1, &Aero1Response2ToSend, sizeof(Aero1Response2ToSend));
    break;
  case AeroMessages::AeroReset: // AeroReset should always be the last element in the enum: Signals to stop the message exchange
    Wireless.writeAckPayload(1, &AeroResetToSend, sizeof(AeroResetToSend));
    break;
  default:
    Wireless.writeAckPayload(1, &AeroModule1ResponseToSend, sizeof(AeroModule1ResponseToSend)); // load the first Response into the buffer
    break;
  }
}
