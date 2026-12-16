#include "ReservoirModule_Web.h"

struct ReservoirModuleCommand ReservoirModuleCommand1ToSend = {ReservoirMessages::ReservoirModuleCommand1};      ///< Command to send will be stored here
struct ReservoirModuleResponse ReservoirModuleResponse1Received = {ReservoirMessages::ReservoirModuleResponse1}; ///< Response will be stored here
struct ReservoirCommand ReservoirCommand1ToSend = {ReservoirMessages::ReservoirCommand1};                        ///< Command to send will be stored here
struct ReservoirResponse ReservoirResponse1Received = {ReservoirMessages::ReservoirResponse1};                   ///< Response will be stored here
struct ReservoirCommonTemplate ReservoirResetToSend = {ReservoirMessages::ReservoirReset};                       ///< Special command to fetch the next Response from the Receiver

/**
 * @brief Constructor, creates an instance of the class, loads the EEPROM stored persistent settings and subscribes to events
 */
ReservoirModule_Web::ReservoirModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::ReservoirModuleSettings *DefaultSettings) : Common(Name), Common_Web(Name), Parent(Parent)
{
  this->DefaultSettings = DefaultSettings;
  updateCommands();
  memcpy_P(this->WirelessChannel, (PGM_P)Name, sizeof(this->WirelessChannel));
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToCommandQueue(this);
  logToSerials(F("ReservoirModule_Web ready"), true, 3);
}

void ReservoirModule_Web::report()
{
  snprintf_P(LongMessage, MaxLongTextLength,
             PSTR("{\"%S\":{\"S\":\"%s\",\"P\":\"%s\",\"T\":\"%s\",\"W\":\"%s\",\"WR\":\"%s\",\"WT\":\"%s\",\"AT\":\"%s\",\"H\":\"%s\"}}"),
             (PGM_P)Name,
             toText(OnlineStatus),
             toText(ReservoirResponse1Received.PH),
             toText(ReservoirResponse1Received.TDS),
             toText(ReservoirResponse1Received.Weight),
             toText(ReservoirResponse1Received.WeightWR),
             toText(ReservoirResponse1Received.WaterTemperature),
             toText(ReservoirResponse1Received.AirTemperature),
             toText(ReservoirResponse1Received.Humidity));
  logToSerials(LongMessage, true, 0);
  snprintf_P(LongMessage, MaxLongTextLength,
             PSTR("{\"%S\":{\"S\":\"%s\",\"P\":\"%s\",\"T\":\"%s\",\"W\":\"%s\",\"WR\":\"%s\",\"WT\":\"%s\",\"AT\":\"%s\",\"H\":\"%s\"}}"),
             (PGM_P)Name,
             toText(OnlineStatus),
             toText(ReservoirResponse1Received.PH),
             toText(ReservoirResponse1Received.TDS),
             toText(ReservoirResponse1Received.Weight),
             toText(ReservoirResponse1Received.WeightWR),
             toText(ReservoirResponse1Received.WaterTemperature),
             toText(ReservoirResponse1Received.AirTemperature),
             toText(ReservoirResponse1Received.Humidity));
  logToSerials(LongMessage, true, 0);
}

/**
 * @brief Process commands received from MQTT subscription or from the ESP-link website
 */
bool ReservoirModule_Web::commandEvent(__attribute__((unused)) char *Command, __attribute__((unused)) char *Data)
{ ///< When a button is pressed on the website
  if (!isThisMine(Command))
  {
    return false;
  }
  else
  {
    if (strcmp_P(ShortMessage, (PGM_P)F("T")) == 0)
    {
      ReservoirCommand1ToSend.TareWeight = true;
      logToSerials(F("Taring reservoir scale"), true, 1);
      logToSerials(F("Taring reservoir scale"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("TW")) == 0)
    {
      ReservoirCommand1ToSend.TareWeightWR = true;
      logToSerials(F("Taring waste scale"), true, 1);
      logToSerials(F("Taring waste scale"), true, 1);
    }
    else
    {
      return false;
    }
    SyncRequested = true;
    return true;
  }
}

void ReservoirModule_Web::refresh_Sec()
{
  Common::refresh_Sec();
  if (SyncRequested)
  {
    SyncRequested = false;
    sendMessages();
  }
}

void ReservoirModule_Web::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  sendMessages();
}

/**
 * @brief Exchange messages with the Reservoir module
 */
void ReservoirModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&ReservoirResetToSend);          ///< special Command, resets communication to first message
  sendCommand(&ReservoirModuleCommand1ToSend); ///< Module specific Command - Response exchange
  sendCommand(&ReservoirCommand1ToSend);       ///< Command - Response exchange
  if (Debug)
  if (Debug)
  {
    logToSerials(F("Message exchange finished"), true, 1);
  }
}

/**
 * @brief Send a single command and process the Response received in the Acknowledgement package
 */
ReservoirMessages ReservoirModule_Web::sendCommand(void *CommandToSend)
{
  ReservoirMessages SequenceIDToSend = ((ReservoirCommonTemplate *)CommandToSend)->SequenceID;
  ReservoirMessages ReceivedSequenceID = NULL;
  if (Debug)
  if (Debug)
  {
    snprintf_P(ShortMessage, MaxShortTextLength, PSTR("Sending: %s"), toText_reservoirSequenceID(SequenceIDToSend));
    logToSerials(ShortMessage, true, 1);
    snprintf_P(ShortMessage, MaxShortTextLength, PSTR("Sending: %s"), toText_reservoirSequenceID(SequenceIDToSend));
    logToSerials(ShortMessage, true, 1);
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
      ReceivedSequenceID = ((ReservoirCommonTemplate *)ReceivedResponse)->SequenceID;
      if (Debug)
      if (Debug)
      {
        snprintf_P(ShortMessage, MaxShortTextLength, PSTR(" ; Response: %s ; Data:"),
                   toText_reservoirSequenceID(ReceivedSequenceID));
        logToSerials(ShortMessage, true, 0);
      }

      switch (ReceivedSequenceID)
      {
      case ReservoirMessages::ReservoirModuleResponse1:
        memcpy(&ReservoirModuleResponse1Received, ReceivedResponse, sizeof(struct ReservoirModuleResponse));
        if (Debug)
        if (Debug)
        {
          logToSerials(ReservoirModuleResponse1Received.Status, true, 1);
        }
        break;
      case ReservoirMessages::ReservoirResponse1:
        memcpy(&ReservoirResponse1Received, ReceivedResponse, sizeof(struct ReservoirResponse));
        if (Debug)
        {
          snprintf_P(ShortMessage, MaxShortTextLength,
                     PSTR(" %d %s %s %s %d %s %s %s"),
                     ReservoirResponse1Received.ConfirmTareWeight,
                     toText(ReservoirResponse1Received.PH),
                     toText(ReservoirResponse1Received.TDS),
                     toText(ReservoirResponse1Received.Weight),
                     ReservoirResponse1Received.ConfirmTareWeightWR,
                     toText(ReservoirResponse1Received.WaterTemperature),
                     toText(ReservoirResponse1Received.AirTemperature),
                     toText(ReservoirResponse1Received.Humidity));
          logToSerials(ShortMessage, true, 0);
        if (Debug)
        {
          snprintf_P(ShortMessage, MaxShortTextLength,
                     PSTR(" %d %s %s %s %d %s %s %s"),
                     ReservoirResponse1Received.ConfirmTareWeight,
                     toText(ReservoirResponse1Received.PH),
                     toText(ReservoirResponse1Received.TDS),
                     toText(ReservoirResponse1Received.Weight),
                     ReservoirResponse1Received.ConfirmTareWeightWR,
                     toText(ReservoirResponse1Received.WaterTemperature),
                     toText(ReservoirResponse1Received.AirTemperature),
                     toText(ReservoirResponse1Received.Humidity));
          logToSerials(ShortMessage, true, 0);
        }
        if (ReservoirCommand1ToSend.TareWeight || ReservoirCommand1ToSend.TareWeightWR)
        {
          SyncRequested = true; ///< Force another message exchange when a command is active
        }
        if (ReservoirResponse1Received.ConfirmTareWeight)
          ReservoirCommand1ToSend.TareWeight = false; // Turn off the Flag once the Receiver confirms processing it
        if (ReservoirResponse1Received.ConfirmTareWeightWR)
          ReservoirCommand1ToSend.TareWeightWR = false;
        break;
      case ReservoirMessages::ReservoirReset:
        if (Debug)
        {
          logToSerials(F("-"), true, 1); ///< Reset messages does not have any data
        }
        break;
      default:
        if (Debug)
        {
          logToSerials(F("SequenceID unknown"), true, 1);
        }
        break;
      }
      LastResponseReceived = millis();
    }
    else
    {
      if (Debug)
        logToSerials(F("Ack received without data"), true, 1);
      if (Debug)
        logToSerials(F("Ack received without data"), true, 1);
    }
  }
  else
  {
    if (Debug)
      logToSerials(F("No response"), true, 1);
    if (millis() - LastResponseReceived > WirelessReceiveTimeout)
    {
      OnlineStatus = false; ///< Comment this out if you have modules that do not return any data
    }
  }
  return ReceivedSequenceID;
}

/**
 * @brief Updates the command sent to the remote Reservoir Module wirelessly
 */
void ReservoirModule_Web::updateCommands()
{
  ReservoirModuleCommand1ToSend.Time = now();
  ReservoirModuleCommand1ToSend.Debug = Debug;
  ReservoirModuleCommand1ToSend.Metric = Metric;
  ReservoirModuleCommand1ToSend.SerialReportDate = Parent->SerialReportDate;
  ReservoirModuleCommand1ToSend.SerialReportMemory = Parent->SerialReportMemory;
  ReservoirModuleCommand1ToSend.SerialReportJSONFriendly = Parent->SerialReportJSONFriendly;
  ReservoirModuleCommand1ToSend.SerialReportJSON = Parent->SerialReportJSON;
  ReservoirModuleCommand1ToSend.SerialReportWireless = Parent->SerialReportWireless;
}