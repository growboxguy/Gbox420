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
  snprintf_P(LongMessage, MaxLongTextLength,
             PSTR("{\"%S\":{\"S\":\"%s\",\"P\":\"%s\",\"W\":\"%s\",\"Ma\":\"%s\""),
             (PGM_P)Name,
             toText(OnlineStatus),
             toText(AeroResponse1Received.Pressure),
             toText(AeroResponse1Received.Weight),
             toText(AeroCommand1ToSend.MaxPressure));

  if (AeroResponse1Received.PressureTankPresent)
  {
    snprintf_P(LongMessage + strlen(LongMessage),
               MaxLongTextLength - strlen(LongMessage),
               PSTR(",\"Mi\":\"%s\""),
               toText(AeroCommand1ToSend.MinPressure));
  }

  snprintf_P(LongMessage + strlen(LongMessage),
             MaxLongTextLength - strlen(LongMessage),
             PSTR(",\"AS\":\"%s\",\"LS\":\"%s\",\"PSt\":\"%s\",\"PS\":\"%s\",\"PT\":\"%s\",\"PP\":\"%s\",\"SE\":\"%s\",\"D\":\"%s\",\"DI\":\"%s\",\"NI\":\"%s\"}}"),
             toText(AeroResponse1Received.AeroState),
             toText(AeroResponse1Received.LastSprayPressure),
             toText((int)AeroResponse1Received.PumpState),
             toText(AeroCommand2ToSend.PumpSpeed),
             toText(AeroCommand2ToSend.PumpTimeOut),
             toText(AeroCommand2ToSend.PumpPrimingTime),
             toText(AeroResponse1Received.SprayEnabled),
             toText(AeroCommand1ToSend.Duration),
             toText(AeroCommand1ToSend.DayInterval),
             toText(AeroCommand1ToSend.NightInterval));

  logToSerials(LongMessage, true, 0);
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
      logToSerials(F("Spray enabled"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayDis")) == 0)
    {
      AeroCommand1ToSend.SprayDisabled = true;
      logToSerials(F("Spray disabled"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayNow")) == 0)
    {
      AeroCommand1ToSend.SprayNow = true;
      logToSerials(F("Starting spray"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("SprayOff")) == 0)
    {
      AeroCommand1ToSend.SprayOff = true;
      logToSerials(F("Stop spray"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpOn")) == 0)
    {
      AeroCommand2ToSend.PumpOn = true;
      logToSerials(F("Aero pump ON"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpOff")) == 0) // Sending a turn OFF command re-enables the pump and resets its status to IDLE
    {
      AeroCommand2ToSend.PumpOff = true;
      logToSerials(F("Aero pump IDLE"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PumpDis")) == 0)
    {
      AeroCommand2ToSend.PumpDisable = true;
      logToSerials(F("Aero pump disabled"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Mix")) == 0)
    {
      AeroCommand2ToSend.MixReservoir = true;
      logToSerials(F("Mixing reservoir"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("T")) == 0)
    {
      AeroCommand2ToSend.TareWeight = true;
      logToSerials(F("Taring aero scale"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Refill")) == 0)
    {
      if (AeroResponse1Received.PressureTankPresent)
      {
        AeroCommand2ToSend.RefillPressureTank = true;
        logToSerials(F("Refilling tank"), true, 1);
      }
      else
      {
        logToSerials(F("Pressure tank not available"), true, 1);
      }
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Drain")) == 0)
    {
      if (AeroResponse1Received.PressureTankPresent)
      {
        AeroCommand2ToSend.DrainPressureTank = true;
        logToSerials(F("Draining tank"), true, 1);
      }
      else
      {
        logToSerials(F("Pressure tank not available"), true, 1);
      }
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("Dur")) == 0)
    {
      DefaultSettings->Duration = toFloat(Data);
      logToSerials(F("Spray duration updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("DInt")) == 0)
    {
      DefaultSettings->DayInterval = toInt(Data);
      logToSerials(F("Day interval updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("NInt")) == 0)
    {
      DefaultSettings->NightInterval = toInt(Data);
      logToSerials(F("Night interval updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PS")) == 0)
    {
      DefaultSettings->PumpSpeed = toInt(Data);
      logToSerials(F("Pump speed updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PT")) == 0)
    {
      DefaultSettings->PumpTimeOut = toInt(Data);
      logToSerials(F("Pump timeout updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PPT")) == 0)
    {
      DefaultSettings->PrimingTime = toInt(Data);
      logToSerials(F("Priming time updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PMn")) == 0)
    {
      DefaultSettings->MinPressure = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("PMx")) == 0)
    {
      DefaultSettings->MaxPressure = toFloat(Data);
      logToSerials(F("Pressure limits updated"), true, 1);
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
}

/**
 * @brief Send a command message and process the response message
 */
AeroMessages AeroModule_Web::sendCommand(void *CommandToSend)
{
  AeroMessages SequenceIDToSend = ((AeroCommonTemplate *)CommandToSend)->SequenceID;
  AeroMessages ReceivedSequenceID = NULL;
  size_t len = 0;
  LongMessage[0] = '\0';

  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_aeroSequenceID(SequenceIDToSend), MaxShortTextLength);
    len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                      PSTR("Sending: %s"), ShortMessage);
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

      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_aeroSequenceID(ReceivedSequenceID), MaxShortTextLength);
      }

      switch (ReceivedSequenceID)
      {
      case AeroMessages::AeroModuleResponse1:
        memcpy(&AeroModuleResponse1Received, ReceivedResponse, sizeof(struct AeroModuleResponse));
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d"),
                            ShortMessage,
                            AeroModuleResponse1Received.Status);
        }
        break;
      case AeroMessages::AeroResponse1:
        memcpy(&AeroResponse1Received, ReceivedResponse, sizeof(struct AeroResponse_P1));
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d %d %d %d %d"),
                            ShortMessage,
                            AeroResponse1Received.ConfirmSprayEnabled,
                            AeroResponse1Received.ConfirmSprayDisabled,
                            AeroResponse1Received.ConfirmSprayNow,
                            AeroResponse1Received.ConfirmSprayOff,
                            (int)AeroResponse1Received.AeroState,
                            AeroResponse1Received.PressureTankPresent,
                            AeroResponse1Received.SprayEnabled,
                            AeroResponse1Received.Pressure,
                            (int)AeroResponse1Received.PumpState,
                            AeroResponse1Received.LastSprayPressure,
                            AeroResponse1Received.Weight);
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
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d"),
                            ShortMessage,
                            AeroResponse2Received.ConfirmPumpOn,
                            AeroResponse2Received.ConfirmPumpOff,
                            AeroResponse2Received.ConfirmPumpDisable,
                            AeroResponse2Received.ConfirmMixReservoir,
                            AeroResponse2Received.ConfirmRefillPressureTank,
                            AeroResponse2Received.ConfirmDrainPressureTank,
                            AeroResponse2Received.ConfirmTareWeight);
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
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: -"), ShortMessage); ///< Reset messages does not have any data
        }
        break;
      default:
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: SequenceID unknown"), ShortMessage);
        }
        break;
      }
      LastResponseReceived = millis();
    }
    else
    {
      if (Debug)
        len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                          PSTR(" ; Ack received without data"));
    }
  }
  else
  {
    if (Debug)
      len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                        PSTR(" ; No response"));
    if (millis() - LastResponseReceived > WirelessReceiveTimeout)
    {
      OnlineStatus = false;
    }
  }

  if (Debug && len > 0)
  {
    logToSerials(LongMessage, true, 1);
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