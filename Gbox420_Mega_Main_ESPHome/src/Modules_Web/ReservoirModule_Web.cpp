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
  strncpy_P((char *)WirelessChannel, (PGM_P)Name, sizeof(WirelessChannel)); ///< The name is the wireless pipe address (first 5 bytes are used), zero padded, never reads past the name
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToCommandQueue(this);
}

void ReservoirModule_Web::report()
{
  const ReservoirResponse &R = ReservoirResponse1Received;
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, toText(OnlineStatus));
  appendField(F("P"), toText(R.PH));
  appendField(F("T"), toText(R.TDS));
  appendField(F("W"), toText(R.Weight));
  appendField(F("WR"), toText(R.WeightWR));
  appendField(F("WT"), toText(R.WaterTemperature));
  appendField(F("AT"), toText(R.AirTemperature));
  appendField(F("H"), toText(R.Humidity));
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

/**
 * @brief Process commands received from MQTT subscription or from the ESP-link website
 */
bool ReservoirModule_Web::commandEvent(char *Command, char * /*Data*/)
{ ///< When a button is pressed on the website
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("T")))
  {
    ReservoirCommand1ToSend.TareWeight = true;
    logToSerials(F("Taring reservoir scale"), true, 1);
  }
  else if (isCmd(PSTR("TW")))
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

void ReservoirModule_Web::refresh_Sec()
{
  if (SyncRequested)
  {
    SyncRequested = false;
    sendMessages();
  }
}

void ReservoirModule_Web::refresh_FiveSec()
{
  sendMessages();
}

/**
 * @brief Exchange messages with the Reservoir module
 */
void ReservoirModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&ReservoirResetToSend, sizeof(ReservoirResetToSend)); ///< special Command, resets communication to first message
  if (!LinkUp)                                                      ///< No acknowledgement: skip the rest, try again at the next refresh
    return;
  sendCommand(&ReservoirModuleCommand1ToSend, sizeof(ReservoirModuleCommand1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&ReservoirCommand1ToSend, sizeof(ReservoirCommand1ToSend));
}

/**
 * @brief Send a single command and process the Response received in the Acknowledgement package
 */
ReservoirMessages ReservoirModule_Web::sendCommand(void *CommandToSend, size_t CommandSize)
{
  ReservoirMessages SequenceIDToSend = ((ReservoirCommonTemplate *)CommandToSend)->SequenceID;
  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_reservoirSequenceID(SequenceIDToSend), ShortMessageLength);
    snprintf_P(LongMessage, LongMessageLength, PSTR("Sending: %s"), ShortMessage);
  }
  if (CommandSize > WirelessPayloadSize)
    CommandSize = WirelessPayloadSize;
  uint8_t Packet[WirelessPayloadSize] = {}; ///< Zero padded copy: the radio sends 32 bytes, the structs are shorter
  memcpy(Packet, CommandToSend, CommandSize);
  ReservoirMessages ReceivedSequenceID = ReservoirMessages::ReservoirReset;
  Parent->Wireless->openWritingPipe(WirelessChannel);
  Parent->Wireless->flush_rx(); ///< Dump all previously received but unprocessed messages
  LinkUp = Parent->Wireless->write(Packet, WirelessPayloadSize);
  if (LinkUp)
  {
    if (Parent->waitForAckPayload()) ///< Gives the nRF24L01+ chip time to update the isAckPayloadAvailable flag (50 ms at most)
    {
      Parent->Wireless->read(ReceivedResponse, WirelessPayloadSize);
      ReceivedSequenceID = ((ReservoirCommonTemplate *)ReceivedResponse)->SequenceID;
      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_reservoirSequenceID(ReceivedSequenceID), ShortMessageLength);
      }
      switch (ReceivedSequenceID)
      {
      case ReservoirMessages::ReservoirModuleResponse1:
        memcpy(&ReservoirModuleResponse1Received, ReceivedResponse, sizeof(struct ReservoirModuleResponse));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d"),
                         ShortMessage,
                         ReservoirModuleResponse1Received.Status);
        }
        break;
      case ReservoirMessages::ReservoirResponse1:
        OnlineStatus = true;
        LastResponseReceived = millis();
        memcpy(&ReservoirResponse1Received, ReceivedResponse, sizeof(struct ReservoirResponse));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d"),
                         ShortMessage,
                         ReservoirResponse1Received.ConfirmTareWeight);
          appendText(toText(ReservoirResponse1Received.PH));
          appendText(toText(ReservoirResponse1Received.TDS));
          appendText(toText(ReservoirResponse1Received.Weight));
          appendText(toText(ReservoirResponse1Received.ConfirmTareWeightWR));
          appendText(toText(ReservoirResponse1Received.WaterTemperature));
          appendText(toText(ReservoirResponse1Received.AirTemperature));
          appendText(toText(ReservoirResponse1Received.Humidity));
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
    ReservoirCommand1ToSend.TareWeight = false; // Commands are not queued for an offline module
    ReservoirCommand1ToSend.TareWeightWR = false;
  }
  if (Debug)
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
  ReservoirModuleCommand1ToSend.SerialReportDate = *Parent->SerialReportDate;
  ReservoirModuleCommand1ToSend.SerialReportMemory = *Parent->SerialReportMemory;
}
