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
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("TW")) == 0)
    {
      ReservoirCommand1ToSend.TareWeightWR = true;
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
}

/**
 * @brief Send a single command and process the Response received in the Acknowledgement package
 */
ReservoirMessages ReservoirModule_Web::sendCommand(void *CommandToSend)
{
  ReservoirMessages SequenceIDToSend = ((ReservoirCommonTemplate *)CommandToSend)->SequenceID;
  ReservoirMessages ReceivedSequenceID = NULL;
  size_t len = 0;
  LongMessage[0] = '\0';

  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_reservoirSequenceID(SequenceIDToSend), MaxShortTextLength);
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
      ReceivedSequenceID = ((ReservoirCommonTemplate *)ReceivedResponse)->SequenceID;

      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_reservoirSequenceID(ReceivedSequenceID), MaxShortTextLength);
      }

      switch (ReceivedSequenceID)
      {
      case ReservoirMessages::ReservoirModuleResponse1:
        memcpy(&ReservoirModuleResponse1Received, ReceivedResponse, sizeof(struct ReservoirModuleResponse));

        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d"),
                            ShortMessage,
                            ReservoirModuleResponse1Received.Status);
        }
        break;
      case ReservoirMessages::ReservoirResponse1:
        memcpy(&ReservoirResponse1Received, ReceivedResponse, sizeof(struct ReservoirResponse));

        if (Debug)
        {
          char phBuf[12];
          char tdsBuf[12];
          char weightBuf[12];
          char waterTempBuf[12];
          char airTempBuf[12];
          char humidityBuf[12];

          strlcpy(phBuf, toText(ReservoirResponse1Received.PH), sizeof(phBuf));
          strlcpy(tdsBuf, toText(ReservoirResponse1Received.TDS), sizeof(tdsBuf));
          strlcpy(weightBuf, toText(ReservoirResponse1Received.Weight), sizeof(weightBuf));
          strlcpy(waterTempBuf, toText(ReservoirResponse1Received.WaterTemperature), sizeof(waterTempBuf));
          strlcpy(airTempBuf, toText(ReservoirResponse1Received.AirTemperature), sizeof(airTempBuf));
          strlcpy(humidityBuf, toText(ReservoirResponse1Received.Humidity), sizeof(humidityBuf));

          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d %s %s %s %d %s %s %s"),
                            ShortMessage,
                            ReservoirResponse1Received.ConfirmTareWeight,
                            phBuf,
                            tdsBuf,
                            weightBuf,
                            ReservoirResponse1Received.ConfirmTareWeightWR,
                            waterTempBuf,
                            airTempBuf,
                            humidityBuf);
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
      {
        len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                          PSTR(" ; Ack received without data"));
      }
    }
  }
  else
  {
    if (Debug)
    {
      len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                        PSTR(" ; No response"));
    }
    if (millis() - LastResponseReceived > WirelessReceiveTimeout)
    {
      OnlineStatus = false; ///< Comment this out if you have modules that do not return any data
    }
  }

  if (Debug && len > 0)
  {
    logToSerials(LongMessage, true, 1);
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