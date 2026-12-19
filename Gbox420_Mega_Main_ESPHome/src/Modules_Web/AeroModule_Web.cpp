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
  strncpy_P((char *)WirelessChannel, (PGM_P)Name, sizeof(WirelessChannel)); ///< The name is the wireless pipe address (first 5 bytes are used), zero padded, never reads past the name
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToCommandQueue(this);
}

/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */
void AeroModule_Web::report()
{
  const AeroResponse_P1 &R = AeroResponse1Received;
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, toText(OnlineStatus));
  appendField(F("TP"), toText(R.PressureTankPresent));
  appendField(F("P"), toText(R.Pressure));
  appendField(F("W"), toText(R.Weight));
  appendField(F("Ma"), toText(AeroCommand1ToSend.MaxPressure));
  if (R.PressureTankPresent)
    appendField(F("Mi"), toText(AeroCommand1ToSend.MinPressure));
  appendField(F("AS"), toText(R.AeroState));
  appendField(F("LS"), toText(R.LastSprayPressure));
  appendField(F("PSt"), toText((int)R.PumpState));
  appendField(F("PS"), toText(AeroCommand2ToSend.PumpSpeed));
  appendField(F("PT"), toText(AeroCommand2ToSend.PumpTimeOut));
  appendField(F("PP"), toText(AeroCommand2ToSend.PumpPrimingTime));
  appendField(F("SE"), toText(R.SprayEnabled));
  appendField(F("D"), toText(AeroCommand1ToSend.Duration));
  appendField(F("DI"), toText(AeroCommand1ToSend.DayInterval));
  appendField(F("NI"), toText(AeroCommand1ToSend.NightInterval));
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

/**
 * @brief Process commands received from MQTT subscription or from the ESP-link website
 */
bool AeroModule_Web::commandEvent(char *Command, char *Data)
{ ///< When a button is pressed on the website
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("SprayEn")))
  {
    AeroCommand1ToSend.SprayEnabled = true;
    logToSerials(F("Spray enabled"), true, 1);
  }
  else if (isCmd(PSTR("SprayDis")))
  {
    AeroCommand1ToSend.SprayDisabled = true;
    logToSerials(F("Spray disabled"), true, 1);
  }
  else if (isCmd(PSTR("SprayNow")))
  {
    AeroCommand1ToSend.SprayNow = true;
    logToSerials(F("Starting spray"), true, 1);
  }
  else if (isCmd(PSTR("SprayOff")))
  {
    AeroCommand1ToSend.SprayOff = true;
    logToSerials(F("Stop spray"), true, 1);
  }
  else if (isCmd(PSTR("PumpOn")))
  {
    AeroCommand2ToSend.PumpOn = true;
    logToSerials(F("Aero pump ON"), true, 1);
  }
  else if (isCmd(PSTR("PumpOff"))) // Sending a turn OFF command re-enables the pump and resets its status to IDLE
  {
    AeroCommand2ToSend.PumpOff = true;
    logToSerials(F("Aero pump IDLE"), true, 1);
  }
  else if (isCmd(PSTR("PumpDis")))
  {
    AeroCommand2ToSend.PumpDisable = true;
    logToSerials(F("Aero pump disabled"), true, 1);
  }
  else if (isCmd(PSTR("Mix")))
  {
    AeroCommand2ToSend.MixReservoir = true;
    logToSerials(F("Mixing reservoir"), true, 1);
  }
  else if (isCmd(PSTR("T")))
  {
    AeroCommand2ToSend.TareWeight = true;
    logToSerials(F("Taring aero scale"), true, 1);
  }
  else if (isCmd(PSTR("Refill")))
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
  else if (isCmd(PSTR("Drain")))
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
  else if (isCmd(PSTR("Dur")))
  {
    DefaultSettings->Duration = toFloat(Data, 0.0f, MaxSprayDuration); // Seconds
    logToSerials(F("Spray duration updated"), true, 1);
  }
  else if (isCmd(PSTR("PMn")))
  {
    float NewMin = toFloat(Data, 0.0f, pressureLimit()); // Max pressure in settings as MaxPressureMetric/MaxPressureImperial
    if (NewMin < DefaultSettings->MaxPressure)
    {
      DefaultSettings->MinPressure = NewMin;
      logToSerials(F("Min pressure updated"), true, 1);
    }
    else
      logToSerials(F("Min pressure must be below max pressure"), true, 1);
  }
  else if (isCmd(PSTR("PMx")))
  {
    float NewMax = toFloat(Data, 0.0f, pressureLimit()); // Max pressure in settings as MaxPressureMetric/MaxPressureImperial
    if (NewMax > DefaultSettings->MinPressure)
    {
      DefaultSettings->MaxPressure = NewMax;
      logToSerials(F("Max pressure updated"), true, 1);
    }
    else
      logToSerials(F("Max pressure must be above min pressure"), true, 1);
  }
  else if (isCmd(PSTR("DI")))
  {
    DefaultSettings->DayInterval = toInt(Data, 1, 1440); // Minutes
    logToSerials(F("Day interval updated"), true, 1);
  }
  else if (isCmd(PSTR("NI")))
  {
    DefaultSettings->NightInterval = toInt(Data, 1, 1440);
    logToSerials(F("Night interval updated"), true, 1);
  }
  else if (isCmd(PSTR("PS")))
  {
    DefaultSettings->PumpSpeed = toInt(Data, 0, 100);
    logToSerials(F("Aero pump speed updated"), true, 1);
  }
  else if (isCmd(PSTR("PT")))
  {
    DefaultSettings->PumpTimeOut = toInt(Data, 0, MaxPumpTimeOut);
    logToSerials(F("Aero pump timeout updated"), true, 1);
  }
  else if (isCmd(PSTR("PP")))
  {
    DefaultSettings->PrimingTime = toInt(Data, 0, 600);
    logToSerials(F("Aero pump priming time updated"), true, 1);
  }
  else
  {
    return false;
  }
  SyncRequested = true;
  return true;
}

/**
 * @brief Refresh state, Called every second
 */
void AeroModule_Web::refresh_Sec()
{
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
  sendMessages();
}

/**
 * @brief Exchange messages with the wireless Aeroponics module
 */
void AeroModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&AeroResetToSend, sizeof(AeroResetToSend)); ///< special Command, resets communication to first message
  if (!LinkUp)                                            ///< No acknowledgement: skip the rest, try again at the next refresh
    return;
  sendCommand(&AeroModuleCommand1ToSend, sizeof(AeroModuleCommand1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&AeroCommand1ToSend, sizeof(AeroCommand1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&AeroCommand2ToSend, sizeof(AeroCommand2ToSend));
}

/**
 * @brief Send a command message and process the response message
 */
AeroMessages AeroModule_Web::sendCommand(void *CommandToSend, size_t CommandSize)
{
  AeroMessages SequenceIDToSend = ((AeroCommonTemplate *)CommandToSend)->SequenceID;
  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_aeroSequenceID(SequenceIDToSend), ShortMessageLength);
    snprintf_P(LongMessage, LongMessageLength, PSTR("Sending: %s"), ShortMessage);
  }
  if (CommandSize > WirelessPayloadSize)
    CommandSize = WirelessPayloadSize;
  uint8_t Packet[WirelessPayloadSize] = {}; ///< Zero padded copy: the radio sends 32 bytes, the structs are shorter
  memcpy(Packet, CommandToSend, CommandSize);
  AeroMessages ReceivedSequenceID = AeroMessages::AeroReset;
  Parent->Wireless->openWritingPipe(WirelessChannel);
  Parent->Wireless->flush_rx(); ///< Dump all previously received but unprocessed messages
  LinkUp = Parent->Wireless->write(Packet, WirelessPayloadSize);
  if (LinkUp)
  {
    if (Parent->waitForAckPayload()) ///< Gives the nRF24L01+ chip time to update the isAckPayloadAvailable flag (50 ms at most)
    {
      Parent->Wireless->read(ReceivedResponse, WirelessPayloadSize);
      ReceivedSequenceID = ((AeroCommonTemplate *)ReceivedResponse)->SequenceID;
      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_aeroSequenceID(ReceivedSequenceID), ShortMessageLength);
      }
      switch (ReceivedSequenceID)
      {
      case AeroMessages::AeroModuleResponse1:
        memcpy(&AeroModuleResponse1Received, ReceivedResponse, sizeof(struct AeroModuleResponse));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d"),
                         ShortMessage,
                         AeroModuleResponse1Received.Status);
        }
        break;
      case AeroMessages::AeroResponse1:
        OnlineStatus = true;
        LastResponseReceived = millis();
        memcpy(&AeroResponse1Received, ReceivedResponse, sizeof(struct AeroResponse_P1));
        if (Debug)
        {
          const AeroResponse_P1 &R = AeroResponse1Received;
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d"),
                         ShortMessage, R.ConfirmSprayEnabled, R.ConfirmSprayDisabled, R.ConfirmSprayNow,
                         R.ConfirmSprayOff, R.AeroState, R.PressureTankPresent, R.SprayEnabled);
          appendText(toText(R.Pressure));
          appendText(toText((int)R.PumpState));
          appendText(toText(R.LastSprayPressure));
          appendText(toText(R.Weight));
        }
        if (AeroCommand1ToSend.SprayEnabled || AeroCommand1ToSend.SprayDisabled || AeroCommand1ToSend.SprayNow || AeroCommand1ToSend.SprayOff)
        {
          SyncRequested = true; ///< Force another message exchange when a command is active
        }
        if (AeroResponse1Received.ConfirmSprayEnabled)
          AeroCommand1ToSend.SprayEnabled = false;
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
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d"),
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
          AeroCommand2ToSend.PumpOn = false;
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
          appendFormat_P(PSTR(" ; Response: %s ; Data: -"), ShortMessage);
        }
        break;
      default:
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: SequenceID unknown"), ShortMessage);
        }
        break;
      }
    }
  }
  else
  {
    if (Debug)
    {
      appendFormat_P(PSTR(" ; No response"));
    }
  }
  // Check module connection timeout after every wireless exchange
  if (millis() - LastResponseReceived > WirelessReceiveTimeout)
  {
    OnlineStatus = false;
    // Commands are not queued for an offline module: they must not fire hours later when it comes back
    AeroCommand1ToSend.SprayEnabled = false;
    AeroCommand1ToSend.SprayDisabled = false;
    AeroCommand1ToSend.SprayNow = false;
    AeroCommand1ToSend.SprayOff = false;
    AeroCommand2ToSend.PumpOn = false;
    AeroCommand2ToSend.PumpOff = false;
    AeroCommand2ToSend.PumpDisable = false;
    AeroCommand2ToSend.MixReservoir = false;
    AeroCommand2ToSend.RefillPressureTank = false;
    AeroCommand2ToSend.DrainPressureTank = false;
    AeroCommand2ToSend.TareWeight = false;
  }
  if (Debug)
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
  AeroModuleCommand1ToSend.SerialReportDate = *Parent->SerialReportDate;
  AeroModuleCommand1ToSend.SerialReportMemory = *Parent->SerialReportMemory;
  AeroCommand1ToSend.DayMode = Parent->getDayMode();
  AeroCommand1ToSend.Duration = DefaultSettings->Duration;
  AeroCommand1ToSend.DayInterval = DefaultSettings->DayInterval;
  AeroCommand1ToSend.NightInterval = DefaultSettings->NightInterval;
  AeroCommand1ToSend.MinPressure = DefaultSettings->MinPressure;
  AeroCommand1ToSend.MaxPressure = DefaultSettings->MaxPressure;
  AeroCommand2ToSend.PumpSpeed = DefaultSettings->PumpSpeed;
  AeroCommand2ToSend.PumpTimeOut = DefaultSettings->PumpTimeOut;
  AeroCommand2ToSend.PumpPrimingTime = DefaultSettings->PrimingTime;
}
