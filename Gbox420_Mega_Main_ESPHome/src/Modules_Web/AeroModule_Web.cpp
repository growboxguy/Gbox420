#include "AeroModule_Web.h"

struct AeroModuleCommand AeroModuleCommand1ToSend = {AeroMessages::AeroModuleCommand1};      ///< Command to send will be stored here
struct AeroModuleResponse AeroModuleResponse1Received = {AeroMessages::AeroModuleResponse1}; ///< Default startup values
struct AeroCommand_P1 AeroCommand1ToSend = {AeroMessages::AeroCommand1};                     ///< Command to send will be stored here
struct AeroResponse_P1 AeroResponse1Received = {AeroMessages::AeroResponse1};                ///< Default startup values
struct AeroCommand_P2 AeroCommand2ToSend = {AeroMessages::AeroCommand2};                     ///< Command to send will be stored here
struct AeroResponse_P2 AeroResponse2Received = {AeroMessages::AeroResponse2};                ///< Default startup values
struct AeroCommonTemplate AeroResetToSend = {AeroMessages::AeroReset};                       ///< Special command to fetch the next Response from the Receiver

/**
 * @brief Constructor: creates an instance of the class, loads the EEPROM stored persistent settings and subscribes to events
 */
AeroModule_Web::AeroModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::AeroModuleSettings *DefaultSettings) : Common(Name), Common_Web(Name), Parent(Parent)
{
  this->DefaultSettings = DefaultSettings;
  updateCommands();
  memcpy_P(this->WirelessChannel, (PGM_P)Name, sizeof(this->WirelessChannel));
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToRefreshQueue_Minute(this);
  Parent->addToCommandQueue(this);
  logToSerials(F("AeroModule_Web ready"), true, 3);
}

/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */
void AeroModule_Web::report()
{
  Common::report();
  ArduinoSerial.print(F("\"S\":\""));
  ArduinoSerial.print(toText(OnlineStatus));
  ArduinoSerial.print(F("\",\"P\":\""));
  ArduinoSerial.print(toText(AeroResponse1Received.Pressure));
  ArduinoSerial.print(F("\",\"W\":\""));
  ArduinoSerial.print(toText(AeroResponse1Received.Weight));
  ArduinoSerial.print(F("\",\"Ma\":\""));
  ArduinoSerial.print(toText(AeroCommand1ToSend.MaxPressure));
  if (AeroResponse1Received.PressureTankPresent)
  {
    ArduinoSerial.print(F("\",\"Mi\":\""));
    ArduinoSerial.print(toText(AeroCommand1ToSend.MinPressure));
    ArduinoSerial.print(F("\",\"AS\":\""));
    ArduinoSerial.print(toText(AeroResponse1Received.AeroState));
  }
  else
  {
    ArduinoSerial.print(F("\",\"AS\":\""));
    ArduinoSerial.print(toText(AeroResponse1Received.AeroState));
  }
  ArduinoSerial.print(F("\",\"LS\":\""));
  ArduinoSerial.print(toText(AeroResponse1Received.LastSprayPressure));
  ArduinoSerial.print(F("\",\"PSt\":\""));
  ArduinoSerial.print(toText((int)AeroResponse1Received.PumpState));
  ArduinoSerial.print(F("\",\"PS\":\""));
  ArduinoSerial.print(toText(AeroCommand2ToSend.PumpSpeed));
  ArduinoSerial.print(F("\",\"PT\":\""));
  ArduinoSerial.print(toText(AeroCommand2ToSend.PumpTimeOut));
  ArduinoSerial.print(F("\",\"PP\":\""));
  ArduinoSerial.print(toText(AeroCommand2ToSend.PumpPrimingTime));
  ArduinoSerial.print(F("\",\"SE\":\""));
  ArduinoSerial.print(toText(AeroResponse1Received.SprayEnabled));
  ArduinoSerial.print(F("\",\"D\":\""));
  ArduinoSerial.print(toText(AeroCommand1ToSend.Duration));
  ArduinoSerial.print(F("\",\"DI\":\""));
  ArduinoSerial.print(toText(AeroCommand1ToSend.DayInterval));
  ArduinoSerial.print(F("\",\"NI\":\""));
  ArduinoSerial.print(toText(AeroCommand1ToSend.NightInterval));
  ArduinoSerial.println(F("\"}}"));
}

/**
 * @brief Process commands received from MQTT subscription or from the ESP-link website
 */
bool AeroModule_Web::commandEvent(__attribute__((unused)) char *Command, __attribute__((unused)) char *Data)
{ ///< When a button is pressed on the website
  if (!isThisMine(Command))
  {
    return false;
  }
  else
  {
    if (strcmp_P(ShortMessage, (PGM_P)F("SprayEn")) == 0)
    {
      AeroCommand1ToSend.SprayEnabled = true;
      Parent->addToLog(F("Spray enabled"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayDis")) == 0)
    {
      AeroCommand1ToSend.SprayDisabled = true;
      Parent->addToLog(F("Spray disabled"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayNow")) == 0)
    {
      AeroCommand1ToSend.SprayNow = true;
      Parent->addToLog(F("Starting spray"));
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayOff")) == 0)
    {
      AeroCommand1ToSend.SprayOff = true;
      Parent->addToLog(F("Stop spray"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpOn")) == 0)
    {
      AeroCommand2ToSend.PumpOn = true;
      Parent->addToLog(F("Aero pump ON"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpOff")) == 0) // Sending a turn OFF command re-enables the pump and resets its status to IDLE
    {
      AeroCommand2ToSend.PumpOff = true;
      Parent->addToLog(F("Aero pump IDLE"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpDis")) == 0)
    {
      AeroCommand2ToSend.PumpDisable = true;
      Parent->addToLog(F("Aero pump disabled"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Mix")) == 0)
    {
      AeroCommand2ToSend.MixReservoir = true;
      Parent->addToLog(F("Mixing reservoir"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("T")) == 0)
    {
      AeroCommand2ToSend.TareWeight = true;
      Parent->addToLog(F("Taring aero scale"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Refill")) == 0)
    {
      if (AeroResponse1Received.PressureTankPresent)
      {
        AeroCommand2ToSend.RefillPressureTank = true;
        Parent->addToLog(F("Refilling tank"), false);
      }
      else
      {
        Parent->addToLog(F("Pressure tank not available"), false);
      }
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Drain")) == 0)
    {
      if (AeroResponse1Received.PressureTankPresent)
      {
        AeroCommand2ToSend.DrainPressureTank = true;
        Parent->addToLog(F("Draining tank"), false);
      }
      else
      {
        Parent->addToLog(F("Pressure tank not available"), false);
      }
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Dur")) == 0)
    {
      DefaultSettings->Duration = toFloat(Data);
      Parent->addToLog(F("Spray duration updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("DInt")) == 0)
    {
      DefaultSettings->DayInterval = toInt(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("NInt")) == 0)
    {
      DefaultSettings->NightInterval = toInt(Data);
      Parent->addToLog(F("Spray interval updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PS")) == 0)
    {
      DefaultSettings->PumpSpeed = toInt(Data);
      Parent->addToLog(F("Pump speed updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PT")) == 0)
    {
      DefaultSettings->PumpTimeOut = toInt(Data);
      Parent->addToLog(F("Pump timeout updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PPT")) == 0)
    {
      DefaultSettings->PrimingTime = toInt(Data);
      Parent->addToLog(F("Priming time updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PMn")) == 0)
    {
      DefaultSettings->MinPressure = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PMx")) == 0)
    {
      DefaultSettings->MaxPressure = toFloat(Data);
      Parent->addToLog(F("Pressure limits updated"), false);
    }
    else
    {
      return false;
    }
    SyncRequested = true;
    return true;
  }
}

/**
 * @brief Refresh state, Called every second
 */
void AeroModule_Web::refresh_Sec()
{
  Common::refresh_Sec();
  if (SyncRequested)
  {
    SyncRequested = false;
    sendMessages();
  }
}

/**
 * @brief Refresh state, Called every five seconds
 */
void AeroModule_Web::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  sendMessages();
}

/**
 * @brief Refresh state, Called every minute
 */
void AeroModule_Web::refresh_Minute()
{
  Common::refresh_Minute();
}

/**
 * @brief Exchange messages with the wireless Aeroponics module
 */
void AeroModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&AeroResetToSend);          ///< special Command, resets communication to first message
  sendCommand(&AeroModuleCommand1ToSend); ///< Command - Response exchange
  sendCommand(&AeroCommand1ToSend);
  sendCommand(&AeroCommand2ToSend); ///< Command - Response exchange
  if (Parent->SerialReportWireless && Debug)
  {
    logToSerials(F("Message exchange finished"), true, 1);
  }
}

/**
 * @brief Send a command message and process the response message
 */
AeroMessages AeroModule_Web::sendCommand(void *CommandToSend)
{
  AeroMessages SequenceIDToSend = ((AeroCommonTemplate *)CommandToSend)->SequenceID;
  AeroMessages ReceivedSequenceID = NULL;
  if (Parent->SerialReportWireless)
  {
    logToSerials(F("Sending:"), false, 1);
    logToSerials(toText_aeroSequenceID(SequenceIDToSend), false, 1);
  }
  Parent->Wireless->openWritingPipe(WirelessChannel);
  Parent->Wireless->flush_rx(); ///< Dump all previously received but unprocessed messages
  if (Parent->Wireless->write(CommandToSend, WirelessPayloadSize))
  {
    delay(50); ///< give a little time to the nRF024L01+ chip to update the isAckPayloadAvailable flag
    if (Parent->Wireless->isAckPayloadAvailable())
    {
      OnlineStatus = true;
      Parent->Wireless->read(ReceivedResponse, WirelessPayloadSize);
      ReceivedSequenceID = ((AeroCommonTemplate *)ReceivedResponse)->SequenceID;
      if (Parent->SerialReportWireless)
      {
        logToSerials(F("; Response:"), false, 1);
        logToSerials(toText_aeroSequenceID(ReceivedSequenceID), false, 1);
        logToSerials(F("; Data:"), false, 1);
      }

      switch (ReceivedSequenceID)
      {
      case AeroMessages::AeroModuleResponse1:
        memcpy(&AeroModuleResponse1Received, ReceivedResponse, sizeof(struct AeroModuleResponse));
        if (Parent->SerialReportWireless)
        {
          logToSerials(AeroModuleResponse1Received.Status, true, 1);
        }
        break;
      case AeroMessages::AeroResponse1:
        memcpy(&AeroResponse1Received, ReceivedResponse, sizeof(struct AeroResponse_P1));
        if (Parent->SerialReportWireless)
        {
          logToSerials(AeroResponse1Received.ConfirmSprayEnabled, false, 1);
          logToSerials(AeroResponse1Received.ConfirmSprayDisabled, false, 1);
          logToSerials(AeroResponse1Received.ConfirmSprayNow, false, 1);
          logToSerials(AeroResponse1Received.ConfirmSprayOff, false, 1);
          logToSerials(toText((int)AeroResponse1Received.AeroState), false, 1);
          logToSerials(AeroResponse1Received.PressureTankPresent, false, 1);
          logToSerials(AeroResponse1Received.SprayEnabled, false, 1);
          logToSerials(AeroResponse1Received.Pressure, false, 1);
          logToSerials(toText((int)AeroResponse1Received.PumpState), false, 1);
          logToSerials(AeroResponse1Received.LastSprayPressure, false, 1);
          logToSerials(AeroResponse1Received.Weight, true, 1);
        }
        if (AeroCommand1ToSend.SprayEnabled || AeroCommand1ToSend.SprayDisabled || AeroCommand1ToSend.SprayNow || AeroCommand1ToSend.SprayOff)
        {
          SyncRequested = true; ///< Force another message exchange when a command is active
        }
        if (AeroResponse1Received.ConfirmSprayEnabled)
          AeroCommand1ToSend.SprayEnabled = false; // Turn off the Flag once the Receiver confirms processing it
        if (AeroResponse1Received.ConfirmSprayDisabled)
          AeroCommand1ToSend.SprayDisabled = false;
        if (AeroResponse1Received.ConfirmSprayNow)
          AeroCommand1ToSend.SprayNow = false;
        if (AeroResponse1Received.ConfirmSprayOff)
          AeroCommand1ToSend.SprayOff = false;
        break;
      case AeroMessages::AeroResponse2:
        memcpy(&AeroResponse2Received, ReceivedResponse, sizeof(struct AeroResponse_P2));
        if (Parent->SerialReportWireless)
        {
          logToSerials(AeroResponse2Received.ConfirmPumpOn, false, 1);
          logToSerials(AeroResponse2Received.ConfirmPumpOff, false, 1);
          logToSerials(AeroResponse2Received.ConfirmPumpDisable, false, 1);
          logToSerials(AeroResponse2Received.ConfirmMixReservoir, false, 1);
          logToSerials(AeroResponse2Received.ConfirmRefillPressureTank, false, 1);
          logToSerials(AeroResponse2Received.ConfirmDrainPressureTank, false, 1);
          logToSerials(AeroResponse2Received.ConfirmTareWeight, true, 1);
        }
        if (AeroCommand2ToSend.PumpOn || AeroCommand2ToSend.PumpOff || AeroCommand2ToSend.PumpDisable || AeroCommand2ToSend.MixReservoir || AeroCommand2ToSend.RefillPressureTank || AeroCommand2ToSend.DrainPressureTank || AeroCommand2ToSend.TareWeight)
        {
          SyncRequested = true; ///< Force another message exchange when a command is active
        }
        if (AeroResponse2Received.ConfirmPumpOn)
          AeroCommand2ToSend.PumpOn = false; // Turn off the Flag once the Receiver confirms processing it
        if (AeroResponse2Received.ConfirmPumpOff)
          AeroCommand2ToSend.PumpOff = false;
        if (AeroResponse2Received.ConfirmPumpDisable)
          AeroCommand2ToSend.PumpDisable = false;
        if (AeroResponse2Received.ConfirmMixReservoir)
          AeroCommand2ToSend.MixReservoir = false;
        if (AeroResponse2Received.ConfirmRefillPressureTank)
          AeroCommand2ToSend.RefillPressureTank = false;
        if (AeroResponse2Received.ConfirmDrainPressureTank)
          AeroCommand2ToSend.DrainPressureTank = false;
        if (AeroResponse2Received.ConfirmTareWeight)
          AeroCommand2ToSend.TareWeight = false;
        break;
      case AeroMessages::AeroReset:
        if (Parent->SerialReportWireless)
        {
          logToSerials(F("-"), true, 1); ///< Reset messages does not have any data
        }
        break;
      default:
        logToSerials(F("SequenceID unknown"), true, 1);
        break;
      }
      LastResponseReceived = millis();
    }
    else
    {
      if (Parent->SerialReportWireless)
        logToSerials(F("; Ack received without data"), true, 1);
    }
  }
  else
  {
    if (Parent->SerialReportWireless)
      logToSerials(F("; No response"), true, 1);
    if (millis() - LastResponseReceived > WirelessReceiveTimeout)
    {
      OnlineStatus = false;
    }
  }
  return ReceivedSequenceID;
}

/**
 * @brief Update the wireless command content
 */
void AeroModule_Web::updateCommands()
{
  AeroModuleCommand1ToSend.Time = now();
  AeroModuleCommand1ToSend.Debug = Debug;
  AeroModuleCommand1ToSend.Metric = Metric;
  AeroModuleCommand1ToSend.SerialReportDate = Parent->SerialReportDate;
  AeroModuleCommand1ToSend.SerialReportMemory = Parent->SerialReportMemory;
  AeroModuleCommand1ToSend.SerialReportJSONFriendly = Parent->SerialReportJSONFriendly;
  AeroModuleCommand1ToSend.SerialReportJSON = Parent->SerialReportJSON;
  AeroModuleCommand1ToSend.SerialReportWireless = Parent->SerialReportWireless;
  AeroCommand1ToSend.DayMode = ((MainModule *)Parent)->getDayMode();
  AeroCommand1ToSend.Duration = DefaultSettings->Duration;
  AeroCommand1ToSend.DayInterval = DefaultSettings->DayInterval;
  AeroCommand1ToSend.NightInterval = DefaultSettings->NightInterval;
  AeroCommand1ToSend.MinPressure = DefaultSettings->MinPressure;
  AeroCommand1ToSend.MaxPressure = DefaultSettings->MaxPressure;
  AeroCommand2ToSend.PumpSpeed = DefaultSettings->PumpSpeed;
  AeroCommand2ToSend.PumpTimeOut = DefaultSettings->PumpTimeOut;
  AeroCommand2ToSend.PumpPrimingTime = DefaultSettings->PrimingTime;
}