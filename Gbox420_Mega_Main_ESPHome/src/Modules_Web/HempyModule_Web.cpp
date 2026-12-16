#include "HempyModule_Web.h"

struct HempyCommonTemplate HempyResetToSend = {HempyMessages::HempyReset};                       ///< Special command to fetch the next Response from the Receiver
struct HempyModuleCommand HempyModuleCommand1ToSend = {HempyMessages::HempyModuleCommand1};      ///< Command to send will be stored here
struct HempyModuleResponse HempyModuleResponse1Received = {HempyMessages::HempyModuleResponse1}; ///< Response will be stored here
// Bucket1
struct HempyBucketCommand1 HempyBucket1Command1ToSend = {HempyMessages::HempyBucket1Command1};      ///< Command to send will be stored here
struct HempyBucketResponse1 HempyBucket1Response1Received = {HempyMessages::HempyBucket1Response1}; ///< Response will be stored here
struct HempyBucketCommand2 HempyBucket1Command2ToSend = {HempyMessages::HempyBucket1Command2};      ///< Command to send will be stored here
struct HempyBucketResponse2 HempyBucket1Response2Received = {HempyMessages::HempyBucket1Response2}; ///< Response will be stored here
// Bucket2
struct HempyBucketCommand1 HempyBucket2Command1ToSend = {HempyMessages::HempyBucket2Command1};      ///< Command to send will be stored here
struct HempyBucketResponse1 HempyBucket2Response1Received = {HempyMessages::HempyBucket2Response1}; ///< Response will be stored here
struct HempyBucketCommand2 HempyBucket2Command2ToSend = {HempyMessages::HempyBucket2Command2};      ///< Command to send will be stored here
struct HempyBucketResponse2 HempyBucket2Response2Received = {HempyMessages::HempyBucket2Response2}; ///< Response will be stored here

/**
 * @brief Constructor: creates an instance of the class, loads the EEPROM stored persistent settings and subscribes to events
 */
HempyModule_Web::HempyModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::HempyModuleSettings *DefaultSettings) : Common(Name), Common_Web(Name), Parent(Parent)
{
  this->DefaultSettings = DefaultSettings;
  updateCommands();
  memcpy_P(this->WirelessChannel, (PGM_P)Name, sizeof(this->WirelessChannel));
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToRefreshQueue_Minute(this);
  Parent->addToCommandQueue(this);
  logToSerials(F("HempyModule_Web ready"), true, 3);
}

/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */

void HempyModule_Web::report()
{
  snprintf_P(LongMessage, MaxLongTextLength,
             PSTR("{\"%S_B1\":{\"H1\":\"%s\",\"P1\":\"%s\",\"PS1\":\"%s\",\"PT1\":\"%s\",\"D1\":\"%s\",\"WB1\":\"%s\",\"DW1\":\"%s\",\"WW1\":\"%s\",\"WI1\":\"%s\",\"SW1\":\"%s\",\"MW1\":\"%s\",\"ET1\":\"%s\",\"OT1\":\"%s\"}}"),
             (PGM_P)Name,
             toText((int)HempyBucket1Response1Received.HempyState),
             toText((int)HempyBucket1Response1Received.PumpState),
             toText(HempyBucket1Command1ToSend.PumpSpeed),
             toText(HempyBucket1Command1ToSend.PumpTimeOut),
             toText(HempyBucket1Command1ToSend.DrainWaitTime),
             toText(HempyBucket1Response1Received.WeightB),
             toText(HempyBucket1Response1Received.DryWeight),
             toText(HempyBucket1Response1Received.WetWeight),
             toText(HempyBucket1Command2ToSend.WateringIncrement),
             toText(HempyBucket1Command2ToSend.StartWeight),
             toText(HempyBucket1Command2ToSend.MaxWeight),
             toText(HempyBucket1Command2ToSend.EvaporationTarget),
             toText(HempyBucket1Command2ToSend.DrainTargetWeight));
  logToSerials(LongMessage, true, 0);

  snprintf_P(LongMessage, MaxLongTextLength,
             PSTR("{\"%S_B2\":{\"H2\":\"%s\",\"P2\":\"%s\",\"PS2\":\"%s\",\"PT2\":\"%s\",\"D2\":\"%s\",\"WB2\":\"%s\",\"DW2\":\"%s\",\"WW2\":\"%s\",\"WI2\":\"%s\",\"SW2\":\"%s\",\"MW2\":\"%s\",\"ET2\":\"%s\",\"OT2\":\"%s\"}}"),
             (PGM_P)Name,
             toText((int)HempyBucket2Response1Received.HempyState),
             toText((int)HempyBucket2Response1Received.PumpState),
             toText(HempyBucket2Command1ToSend.PumpSpeed),
             toText(HempyBucket2Command1ToSend.PumpTimeOut),
             toText(HempyBucket2Command1ToSend.DrainWaitTime),
             toText(HempyBucket2Response1Received.WeightB),
             toText(HempyBucket2Response1Received.DryWeight),
             toText(HempyBucket2Response1Received.WetWeight),
             toText(HempyBucket2Command2ToSend.WateringIncrement),
             toText(HempyBucket2Command2ToSend.StartWeight),
             toText(HempyBucket2Command2ToSend.MaxWeight),
             toText(HempyBucket2Command2ToSend.EvaporationTarget),
             toText(HempyBucket2Command2ToSend.DrainTargetWeight));
  logToSerials(LongMessage, true, 0);
}

bool HempyModule_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
  {
    return false;
  }
  else
  {
    // Bucket1
    if (strcmp_P(ShortMessage, (PGM_P)F("B1On")) == 0)
    {
      HempyBucket1Command1ToSend.StartWatering = true;
      logToSerials(F("B1 watering"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1Off")) == 0)
    {
      HempyBucket1Command1ToSend.StopWatering = true;
      logToSerials(F("B1 stopping watering"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1Dis")) == 0)
    {
      HempyBucket1Command1ToSend.Disable = true;
      logToSerials(F("B1 disabled"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1TareB")) == 0)
    {
      HempyBucket1Command1ToSend.TareWeightB = true;
      logToSerials(F("B1 scale tare"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1TareDW")) == 0)
    {
      HempyBucket1Command1ToSend.TareWeightDW = true;
      logToSerials(F("B1 Dry/Wet tare"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1WI")) == 0)
    {
      DefaultSettings->WateringIncrement_B1 = toFloat(Data);
      logToSerials(F("B1 watering increment set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1SW")) == 0)
    {
      DefaultSettings->StartWeight_B1 = toFloat(Data);
      logToSerials(F("B1 start weight set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1MW")) == 0)
    {
      DefaultSettings->MaxWeight_B1 = toFloat(Data);
      logToSerials(F("B1 weight limits set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1DT")) == 0)
    {
      DefaultSettings->DrainTargetWeight_B1 = toFloat(Data);
      logToSerials(F("B1 drain target weight set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1ET")) == 0)
    {
      DefaultSettings->EvaporationTarget_B1 = toFloat(Data);
      logToSerials(F("B1 targets updated"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1PS")) == 0)
    {
      DefaultSettings->PumpSpeed_B1 = toInt(Data);
      logToSerials(F("B1 pump speed set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1T")) == 0)
    {
      DefaultSettings->PumpTimeOut_B1 = toInt(Data);
      logToSerials(F("B1 pump timeout set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1D")) == 0)
    {
      DefaultSettings->DrainWaitTime_B1 = toInt(Data);
      logToSerials(F("B1 drain wait time set"), true, 1);
    }
    // Bucket2
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2On")) == 0)
    {
      HempyBucket2Command1ToSend.StartWatering = true;
      logToSerials(F("B2 watering"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2Off")) == 0)
    {
      HempyBucket2Command1ToSend.StopWatering = true;
      logToSerials(F("B2 stop watering"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2Dis")) == 0)
    {
      HempyBucket2Command1ToSend.Disable = true;
      logToSerials(F("B2 disabled"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2TareB")) == 0)
    {
      HempyBucket2Command1ToSend.TareWeightB = true;
      logToSerials(F("B2 scale tare"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2TareDW")) == 0)
    {
      HempyBucket2Command1ToSend.TareWeightDW = true;
      logToSerials(F("B2 drain weight tare"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2WI")) == 0)
    {
      DefaultSettings->WateringIncrement_B2 = toFloat(Data);
      logToSerials(F("B2 watering increment set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2SW")) == 0)
    {
      DefaultSettings->StartWeight_B2 = toFloat(Data);
      logToSerials(F("B2 start weight set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2MW")) == 0)
    {
      DefaultSettings->MaxWeight_B2 = toFloat(Data);
      logToSerials(F("B2 max weight set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2DT")) == 0)
    {
      DefaultSettings->DrainTargetWeight_B2 = toFloat(Data);
      logToSerials(F("B2 drain target weight set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2ET")) == 0)
    {
      DefaultSettings->EvaporationTarget_B2 = toFloat(Data);
      logToSerials(F("B2 evaporation target set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2PS")) == 0)
    {
      DefaultSettings->PumpSpeed_B2 = toInt(Data);
      logToSerials(F("B2 pump speed set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2T")) == 0)
    {
      DefaultSettings->PumpTimeOut_B2 = toInt(Data);
      logToSerials(F("B2 pump timeout set"), true, 1);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2D")) == 0)
    {
      DefaultSettings->DrainWaitTime_B2 = toInt(Data);
      logToSerials(F("B2 drain wait time set"), true, 1);
    }
    else
    {
      return false;
    }
    SyncRequested = true;
    return true;
  }
}

void HempyModule_Web::refresh_Sec()
{
  Common::refresh_Sec();
  if (SyncRequested)
  {
    SyncRequested = false;
    // syncModule(WirelessChannel,&Command,&Response);
    sendMessages();
  }
}

void HempyModule_Web::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  // syncModule(WirelessChannel,&Command,&Response);
  sendMessages();
}

void HempyModule_Web::refresh_Minute()
{
  Common::refresh_Minute();
}

void HempyModule_Web::sendMessages()
{
  updateCommands();
  sendCommand(&HempyResetToSend);           ///< special Command, resets communication to first message
  sendCommand(&HempyModuleCommand1ToSend);  ///< Command - Response exchange
  sendCommand(&HempyBucket1Command1ToSend); ///< Command - Response exchange
  sendCommand(&HempyBucket1Command2ToSend); ///< Command - Response exchange
  sendCommand(&HempyBucket2Command1ToSend); ///< Command - Response exchange
  sendCommand(&HempyBucket2Command2ToSend); ///< Command - Response exchange
}

HempyMessages HempyModule_Web::sendCommand(void *CommandToSend)
{
  HempyMessages SequenceIDToSend = ((HempyCommonTemplate *)CommandToSend)->SequenceID;
  HempyMessages ReceivedSequenceID = NULL;
  size_t len = 0;
  LongMessage[0] = '\0';

  if (Debug)
  {
    strlcpy_P(ShortMessage, (PGM_P)toText_hempySequenceID(SequenceIDToSend), MaxShortTextLength);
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
      OnlineStatus = true; ///< Mark that the module responded
      Parent->Wireless->read(ReceivedResponse, WirelessPayloadSize);
      ReceivedSequenceID = ((HempyCommonTemplate *)ReceivedResponse)->SequenceID;

      if (Debug)
      {
        strlcpy_P(ShortMessage, (PGM_P)toText_hempySequenceID(ReceivedSequenceID), MaxShortTextLength);
      }

      switch (ReceivedSequenceID)
      {
      case HempyMessages::HempyModuleResponse1:
        memcpy(&HempyModuleResponse1Received, ReceivedResponse, sizeof(struct HempyModuleResponse));
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d"),
                            ShortMessage,
                            HempyModuleResponse1Received.Status);
        }
        break;
      case HempyMessages::HempyBucket1Response1:
        memcpy(&HempyBucket1Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d %d %d %d"),
                            ShortMessage,
                            HempyBucket1Response1Received.ConfirmDisable,
                            HempyBucket1Response1Received.ConfirmStartWatering,
                            HempyBucket1Response1Received.ConfirmStopWatering,
                            HempyBucket1Response1Received.ConfirmTareWeightB,
                            HempyBucket1Response1Received.ConfirmTareWeightDW,
                            (int)HempyBucket1Response1Received.HempyState,
                            (int)HempyBucket1Response1Received.PumpState,
                            HempyBucket1Response1Received.WeightB,
                            HempyBucket1Response1Received.DryWeight,
                            HempyBucket1Response1Received.WetWeight);
        }
        if (HempyBucket1Command1ToSend.Disable || HempyBucket1Command1ToSend.StartWatering || HempyBucket1Command1ToSend.StopWatering || HempyBucket1Command1ToSend.TareWeightB || HempyBucket1Command1ToSend.TareWeightDW) ///< Turn off command flags
        {
          SyncRequested = true; ///< Force a second packet to actualize the response
        }
        if (HempyBucket1Response1Received.ConfirmDisable)
          HempyBucket1Command1ToSend.Disable = false; // Turn off the Flag once the Receiver confirms processing it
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
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: -"), ShortMessage); ///< HempyBucket1Response2 messages does not have any data
        }
        break;
      case HempyMessages::HempyBucket2Response1:
        memcpy(&HempyBucket2Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Debug)
        {
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: %d %d %d %d %d %d %d %d %d %d"),
                            ShortMessage,
                            HempyBucket2Response1Received.ConfirmDisable,
                            HempyBucket2Response1Received.ConfirmStartWatering,
                            HempyBucket2Response1Received.ConfirmStopWatering,
                            HempyBucket2Response1Received.ConfirmTareWeightB,
                            HempyBucket2Response1Received.ConfirmTareWeightDW,
                            (int)HempyBucket2Response1Received.HempyState,
                            (int)HempyBucket2Response1Received.PumpState,
                            HempyBucket2Response1Received.WeightB,
                            HempyBucket2Response1Received.DryWeight,
                            HempyBucket2Response1Received.WetWeight);
        }
        if (HempyBucket2Command1ToSend.Disable || HempyBucket2Command1ToSend.StartWatering || HempyBucket2Command1ToSend.StopWatering || HempyBucket2Command1ToSend.TareWeightB || HempyBucket2Command1ToSend.TareWeightDW) ///< Turn off command flags
        {
          SyncRequested = true; ///< Force another message exchange when a command is active
        }
        if (HempyBucket2Response1Received.ConfirmDisable)
          HempyBucket2Command1ToSend.Disable = false; // Turn off the Flag once the Receiver confirms processing it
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
          len += snprintf_P(LongMessage + len, MaxLongTextLength - len,
                            PSTR(" ; Response: %s ; Data: -"), ShortMessage); ///< HempyBucket2Response2 messages does not have any data
        }
        break;
      case HempyMessages::HempyReset:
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
                          PSTR(" ; Ack received without data")); ///< Indicates a communication problem - Make sure to have bypass capacitors across the 3.3V power line and ground powering the nRF24L01+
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

void HempyModule_Web::updateCommands()
{
  HempyModuleCommand1ToSend.Time = now();
  HempyModuleCommand1ToSend.Debug = Debug;
  HempyModuleCommand1ToSend.Metric = Metric;
  HempyModuleCommand1ToSend.SerialReportDate = Parent->SerialReportDate;
  HempyModuleCommand1ToSend.SerialReportMemory = Parent->SerialReportMemory;
  HempyModuleCommand1ToSend.SerialReportJSONFriendly = Parent->SerialReportJSONFriendly;
  HempyModuleCommand1ToSend.SerialReportJSON = Parent->SerialReportJSON;
  HempyModuleCommand1ToSend.SerialReportWireless = Parent->SerialReportWireless;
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