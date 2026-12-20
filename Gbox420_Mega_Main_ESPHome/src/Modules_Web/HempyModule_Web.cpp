/*! \file
 *  \brief     Implementation of the HempyModule_Web class, documented in HempyModule_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "HempyModule_Web.h"

static struct HempyCommonTemplate HempyResetToSend = {HempyMessages::HempyReset};                       ///< Special command to fetch the next Response from the Receiver
static struct HempyModuleCommand HempyModuleCommand1ToSend = {HempyMessages::HempyModuleCommand1};      ///< Command to send will be stored here
static struct HempyModuleResponse HempyModuleResponse1Received = {HempyMessages::HempyModuleResponse1}; ///< Response will be stored here
// Bucket1
static struct HempyBucketCommand1 HempyBucket1Command1ToSend = {HempyMessages::HempyBucket1Command1};      ///< Command to send will be stored here
static struct HempyBucketResponse1 HempyBucket1Response1Received = {HempyMessages::HempyBucket1Response1}; ///< Response will be stored here
static struct HempyBucketCommand2 HempyBucket1Command2ToSend = {HempyMessages::HempyBucket1Command2};      ///< Command to send will be stored here
static struct HempyBucketResponse2 HempyBucket1Response2Received = {HempyMessages::HempyBucket1Response2}; ///< Response will be stored here
// Bucket2
static struct HempyBucketCommand1 HempyBucket2Command1ToSend = {HempyMessages::HempyBucket2Command1};      ///< Command to send will be stored here
static struct HempyBucketResponse1 HempyBucket2Response1Received = {HempyMessages::HempyBucket2Response1}; ///< Response will be stored here
static struct HempyBucketCommand2 HempyBucket2Command2ToSend = {HempyMessages::HempyBucket2Command2};      ///< Command to send will be stored here
static struct HempyBucketResponse2 HempyBucket2Response2Received = {HempyMessages::HempyBucket2Response2}; ///< Response will be stored here

HempyModule_Web::HempyModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::HempyModuleSettings *DefaultSettings) : Common(Name), Common_Web(Name), Parent(Parent)
{
  this->DefaultSettings = DefaultSettings;
  updateCommands();
  strncpy_P((char *)WirelessChannel, (PGM_P)Name, sizeof(WirelessChannel)); // The name is the wireless pipe address (first 5 bytes are used), zero padded, never reads past the name
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToCommandQueue(this);
}

static void reportBucket(const __FlashStringHelper *Name, const char *No, bool Online,
                         const HempyBucketResponse1 &R, const HempyBucketCommand1 &C1, const HempyBucketCommand2 &C2)
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S_B%s\":{\"S\":\"%s\""), (PGM_P)Name, No, toText(Online));
  appendField(F("H"), toText((int)R.HempyState), No);
  appendField(F("P"), toText((int)R.PumpState), No);
  appendField(F("PS"), toText(C1.PumpSpeed), No);
  appendField(F("PT"), toText(C1.PumpTimeOut), No);
  appendField(F("D"), toText(C1.DrainWaitTime), No);
  appendField(F("WB"), toText(R.WeightB), No);
  appendField(F("DW"), toText(R.DryWeight), No);
  appendField(F("WW"), toText(R.WetWeight), No);
  appendField(F("WI"), toText(C2.WateringIncrement), No);
  appendField(F("SW"), toText(C2.StartWeight), No);
  appendField(F("MW"), toText(C2.MaxWeight), No);
  appendField(F("ET"), toText(C2.EvaporationTarget), No);
  appendField(F("OT"), toText(C2.DrainTargetWeight), No);
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

void HempyModule_Web::report()
{
  reportBucket(Name, "1", OnlineStatus, HempyBucket1Response1Received, HempyBucket1Command1ToSend, HempyBucket1Command2ToSend);
  reportBucket(Name, "2", OnlineStatus, HempyBucket2Response1Received, HempyBucket2Command1ToSend, HempyBucket2Command2ToSend);
}

bool HempyModule_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  // Bucket1
  if (isCmd(PSTR("B1On")))
  {
    HempyBucket1Command1ToSend.StartWatering = true;
    logToSerials(F("B1 watering"), true, 1);
  }
  else if (isCmd(PSTR("B1Off")))
  {
    HempyBucket1Command1ToSend.StopWatering = true;
    logToSerials(F("B1 stopping watering"), true, 1);
  }
  else if (isCmd(PSTR("B1Dis")))
  {
    HempyBucket1Command1ToSend.Disable = true;
    logToSerials(F("B1 disabled"), true, 1);
  }
  else if (isCmd(PSTR("B1TareB")))
  {
    HempyBucket1Command1ToSend.TareWeightB = true;
    logToSerials(F("B1 scale tare"), true, 1);
  }
  else if (isCmd(PSTR("B1TareDW")))
  {
    HempyBucket1Command1ToSend.TareWeightDW = true;
    logToSerials(F("B1 Dry/Wet tare"), true, 1);
  }
  else if (isCmd(PSTR("B1WI")))
  {
    DefaultSettings->WateringIncrement_B1 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B1 watering increment set"), true, 1);
  }
  else if (isCmd(PSTR("B1SW")))
  {
    DefaultSettings->StartWeight_B1 = toFloat(Data, 0.0f, Metric ? MaxWeightMetric : MaxWeightImperial);
    logToSerials(F("B1 start weight set"), true, 1);
  }
  else if (isCmd(PSTR("B1MW")))
  {
    DefaultSettings->MaxWeight_B1 = toFloat(Data, 0.0f, Metric ? MaxWeightMetric : MaxWeightImperial);
    logToSerials(F("B1 weight limits set"), true, 1);
  }
  else if (isCmd(PSTR("B1DT")))
  {
    DefaultSettings->DrainTargetWeight_B1 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B1 drain target weight set"), true, 1);
  }
  else if (isCmd(PSTR("B1ET")))
  {
    DefaultSettings->EvaporationTarget_B1 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B1 targets updated"), true, 1);
  }
  else if (isCmd(PSTR("B1PS")))
  {
    DefaultSettings->PumpSpeed_B1 = toInt(Data, 0, 100);
    logToSerials(F("B1 pump speed set"), true, 1);
  }
  else if (isCmd(PSTR("B1T")))
  {
    DefaultSettings->PumpTimeOut_B1 = toInt(Data, 0, MaxPumpTimeOut); // Timeout between 0-10min
    logToSerials(F("B1 pump timeout set"), true, 1);
  }
  else if (isCmd(PSTR("B1D")))
  {
    DefaultSettings->DrainWaitTime_B1 = toInt(Data, 0, MaxPumpTimeOut); // Timeout between 0-10min
    logToSerials(F("B1 drain wait time set"), true, 1);
  }
  // Bucket2
  else if (isCmd(PSTR("B2On")))
  {
    HempyBucket2Command1ToSend.StartWatering = true;
    logToSerials(F("B2 watering"), true, 1);
  }
  else if (isCmd(PSTR("B2Off")))
  {
    HempyBucket2Command1ToSend.StopWatering = true;
    logToSerials(F("B2 stop watering"), true, 1);
  }
  else if (isCmd(PSTR("B2Dis")))
  {
    HempyBucket2Command1ToSend.Disable = true;
    logToSerials(F("B2 disabled"), true, 1);
  }
  else if (isCmd(PSTR("B2TareB")))
  {
    HempyBucket2Command1ToSend.TareWeightB = true;
    logToSerials(F("B2 scale tare"), true, 1);
  }
  else if (isCmd(PSTR("B2TareDW")))
  {
    HempyBucket2Command1ToSend.TareWeightDW = true;
    logToSerials(F("B2 drain weight tare"), true, 1);
  }
  else if (isCmd(PSTR("B2WI")))
  {
    DefaultSettings->WateringIncrement_B2 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B2 watering increment set"), true, 1);
  }
  else if (isCmd(PSTR("B2SW")))
  {
    DefaultSettings->StartWeight_B2 = toFloat(Data, 0.0f, Metric ? MaxWeightMetric : MaxWeightImperial);
    logToSerials(F("B2 start weight set"), true, 1);
  }
  else if (isCmd(PSTR("B2MW")))
  {
    DefaultSettings->MaxWeight_B2 = toFloat(Data, 0.0f, Metric ? MaxWeightMetric : MaxWeightImperial);
    logToSerials(F("B2 max weight set"), true, 1);
  }
  else if (isCmd(PSTR("B2DT")))
  {
    DefaultSettings->DrainTargetWeight_B2 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B2 drain target weight set"), true, 1);
  }
  else if (isCmd(PSTR("B2ET")))
  {
    DefaultSettings->EvaporationTarget_B2 = toFloat(Data, 0.0f, Metric ? MaxSmallWeightMetric : MaxSmallWeightImperial);
    logToSerials(F("B2 evaporation target set"), true, 1);
  }
  else if (isCmd(PSTR("B2PS")))
  {
    DefaultSettings->PumpSpeed_B2 = toInt(Data, 0, 100);
    logToSerials(F("B2 pump speed set"), true, 1);
  }
  else if (isCmd(PSTR("B2T")))
  {
    DefaultSettings->PumpTimeOut_B2 = toInt(Data, 0, MaxPumpTimeOut); // Timeout between 0-10min
    logToSerials(F("B2 pump timeout set"), true, 1);
  }
  else if (isCmd(PSTR("B2D")))
  {
    DefaultSettings->DrainWaitTime_B2 = toInt(Data, 0, MaxPumpTimeOut); // Timeout between 0-10min
    logToSerials(F("B2 drain wait time set"), true, 1);
  }
  else
  {
    return false;
  }
  SyncRequested = true;
  return true;
}

void HempyModule_Web::refresh_Sec()
{
  if (SyncRequested)
  {
    SyncRequested = false;
    updateCommands();
    sendMessages();
  }
}

void HempyModule_Web::refresh_FiveSec()
{
  sendMessages();
}

void HempyModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&HempyResetToSend, sizeof(HempyResetToSend)); // special Command, resets communication to first message
  if (!LinkUp)                                              // No acknowledgement: skip the rest, try again at the next refresh
    return;
  sendCommand(&HempyModuleCommand1ToSend, sizeof(HempyModuleCommand1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&HempyBucket1Command1ToSend, sizeof(HempyBucket1Command1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&HempyBucket1Command2ToSend, sizeof(HempyBucket1Command2ToSend));
  if (!LinkUp)
    return;
  sendCommand(&HempyBucket2Command1ToSend, sizeof(HempyBucket2Command1ToSend));
  if (!LinkUp)
    return;
  sendCommand(&HempyBucket2Command2ToSend, sizeof(HempyBucket2Command2ToSend));
}

void HempyModule_Web::dropPendingCommands(HempyBucketCommand1 &C)
{
  C.Disable = false;
  C.StartWatering = false;
  C.StopWatering = false;
  C.TareWeightB = false;
  C.TareWeightDW = false;
}

HempyMessages HempyModule_Web::sendCommand(void *CommandToSend, size_t CommandSize)
{
  HempyMessages SequenceIDToSend = ((HempyCommonTemplate *)CommandToSend)->SequenceID;
  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_hempySequenceID(SequenceIDToSend), ShortMessageLength);
    snprintf_P(LongMessage, LongMessageLength, PSTR("Sending: %s"), ShortMessage);
  }
  if (CommandSize > WirelessPayloadSize)
    CommandSize = WirelessPayloadSize;
  uint8_t Packet[WirelessPayloadSize] = {}; // Zero padded copy: the radio sends 32 bytes, the structs are shorter
  memcpy(Packet, CommandToSend, CommandSize);
  HempyMessages ReceivedSequenceID = HempyMessages::HempyReset;
  Parent->Wireless->openWritingPipe(WirelessChannel);
  Parent->Wireless->flush_rx(); // Dump all previously received but unprocessed messages
  LinkUp = Parent->Wireless->write(Packet, WirelessPayloadSize);
  if (LinkUp)
  {
    if (Parent->waitForAckPayload()) // Gives the nRF24L01+ chip time to update the isAckPayloadAvailable flag (50 ms at most)
    {
      Parent->Wireless->read(ReceivedResponse, WirelessPayloadSize);
      ReceivedSequenceID = ((HempyCommonTemplate *)ReceivedResponse)->SequenceID;
      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_hempySequenceID(ReceivedSequenceID), ShortMessageLength);
      }
      switch (ReceivedSequenceID)
      {
      case HempyMessages::HempyModuleResponse1:
        memcpy(&HempyModuleResponse1Received, ReceivedResponse, sizeof(struct HempyModuleResponse));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d"),
                         ShortMessage,
                         HempyModuleResponse1Received.Status);
        }
        break;
      case HempyMessages::HempyBucket1Response1:
        OnlineStatus = true;
        LastResponseReceived = millis();
        memcpy(&HempyBucket1Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Debug)
        {
          const HempyBucketResponse1 &R = HempyBucket1Response1Received;
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d"),
                         ShortMessage,
                         R.ConfirmDisable,
                         R.ConfirmStartWatering,
                         R.ConfirmStopWatering,
                         R.ConfirmTareWeightB,
                         R.ConfirmTareWeightDW,
                         (int)R.HempyState,
                         (int)R.PumpState);
          appendText(toText(R.WeightB));
          appendText(toText(R.DryWeight));
          appendText(toText(R.WetWeight));
        }

        if (HempyBucket1Command1ToSend.Disable || HempyBucket1Command1ToSend.StartWatering || HempyBucket1Command1ToSend.StopWatering || HempyBucket1Command1ToSend.TareWeightB || HempyBucket1Command1ToSend.TareWeightDW)
        {
          SyncRequested = true; // Force a second packet to actualize the response
        }

        if (HempyBucket1Response1Received.ConfirmDisable)
          HempyBucket1Command1ToSend.Disable = false;

        if (HempyBucket1Response1Received.ConfirmStartWatering)
          HempyBucket1Command1ToSend.StartWatering = false;

        if (HempyBucket1Response1Received.ConfirmStopWatering)
          HempyBucket1Command1ToSend.StopWatering = false;

        if (HempyBucket1Response1Received.ConfirmTareWeightB)
          HempyBucket1Command1ToSend.TareWeightB = false;

        if (HempyBucket1Response1Received.ConfirmTareWeightDW)
          HempyBucket1Command1ToSend.TareWeightDW = false;

        break;

      case HempyMessages::HempyBucket1Response2:
        memcpy(&HempyBucket1Response2Received, ReceivedResponse, sizeof(struct HempyBucketResponse2));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: -"), ShortMessage);
        }
        break;

      case HempyMessages::HempyBucket2Response1:
        OnlineStatus = true;
        LastResponseReceived = millis();
        memcpy(&HempyBucket2Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Debug)
        {
          const HempyBucketResponse1 &R = HempyBucket2Response1Received;
          appendFormat_P(PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d"),
                         ShortMessage,
                         R.ConfirmDisable,
                         R.ConfirmStartWatering,
                         R.ConfirmStopWatering,
                         R.ConfirmTareWeightB,
                         R.ConfirmTareWeightDW,
                         (int)R.HempyState,
                         (int)R.PumpState);
          appendText(toText(R.WeightB));
          appendText(toText(R.DryWeight));
          appendText(toText(R.WetWeight));
        }
        if (HempyBucket2Command1ToSend.Disable || HempyBucket2Command1ToSend.StartWatering || HempyBucket2Command1ToSend.StopWatering || HempyBucket2Command1ToSend.TareWeightB || HempyBucket2Command1ToSend.TareWeightDW)
        {
          SyncRequested = true; // Force another message exchange when a command is active
        }
        if (HempyBucket2Response1Received.ConfirmDisable)
          HempyBucket2Command1ToSend.Disable = false;
        if (HempyBucket2Response1Received.ConfirmStartWatering)
          HempyBucket2Command1ToSend.StartWatering = false;
        if (HempyBucket2Response1Received.ConfirmStopWatering)
          HempyBucket2Command1ToSend.StopWatering = false;
        if (HempyBucket2Response1Received.ConfirmTareWeightB)
          HempyBucket2Command1ToSend.TareWeightB = false;
        if (HempyBucket2Response1Received.ConfirmTareWeightDW)
          HempyBucket2Command1ToSend.TareWeightDW = false;
        break;
      case HempyMessages::HempyBucket2Response2:
        memcpy(&HempyBucket2Response2Received, ReceivedResponse, sizeof(struct HempyBucketResponse2));
        if (Debug)
        {
          appendFormat_P(PSTR(" ; Response: %s ; Data: -"), ShortMessage);
        }
        break;
      case HempyMessages::HempyReset:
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
    dropPendingCommands(HempyBucket1Command1ToSend); // Commands are not queued for an offline module
    dropPendingCommands(HempyBucket2Command1ToSend);
  }
  if (Debug)
  {
    logToSerials(LongMessage, true, 1);
  }
  return ReceivedSequenceID;
}

void HempyModule_Web::updateCommands()
{
  HempyModuleCommand1ToSend.Time = now();
  HempyModuleCommand1ToSend.Debug = Debug;
  HempyModuleCommand1ToSend.Metric = Metric;
  HempyModuleCommand1ToSend.SerialReportDate = *Parent->SerialReportDate;
  HempyModuleCommand1ToSend.SerialReportMemory = *Parent->SerialReportMemory;

  // Bucket1
  HempyBucket1Command1ToSend.DrainWaitTime = DefaultSettings->DrainWaitTime_B1;
  HempyBucket1Command1ToSend.PumpSpeed = DefaultSettings->PumpSpeed_B1;
  HempyBucket1Command1ToSend.PumpTimeOut = DefaultSettings->PumpTimeOut_B1;
  HempyBucket1Command2ToSend.StartWeight = DefaultSettings->StartWeight_B1;
  HempyBucket1Command2ToSend.WateringIncrement = DefaultSettings->WateringIncrement_B1;
  HempyBucket1Command2ToSend.EvaporationTarget = DefaultSettings->EvaporationTarget_B1;
  HempyBucket1Command2ToSend.DrainTargetWeight = DefaultSettings->DrainTargetWeight_B1;
  HempyBucket1Command2ToSend.MaxWeight = DefaultSettings->MaxWeight_B1;
  // Bucket2
  HempyBucket2Command1ToSend.DrainWaitTime = DefaultSettings->DrainWaitTime_B2;
  HempyBucket2Command1ToSend.PumpSpeed = DefaultSettings->PumpSpeed_B2;
  HempyBucket2Command1ToSend.PumpTimeOut = DefaultSettings->PumpTimeOut_B2;
  HempyBucket2Command2ToSend.WateringIncrement = DefaultSettings->WateringIncrement_B2;
  HempyBucket2Command2ToSend.StartWeight = DefaultSettings->StartWeight_B2;
  HempyBucket2Command2ToSend.EvaporationTarget = DefaultSettings->EvaporationTarget_B2;
  HempyBucket2Command2ToSend.DrainTargetWeight = DefaultSettings->DrainTargetWeight_B2;
  HempyBucket2Command2ToSend.MaxWeight = DefaultSettings->MaxWeight_B2;
}