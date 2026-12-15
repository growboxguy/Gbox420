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
  ArduinoSerial.print(F("{\""));
  ArduinoSerial.print((const __FlashStringHelper*)Name); // use ArduinoSerial.print(Name) if Name is in RAM
  ArduinoSerial.print(F("_B1\":{\"H1\":\""));
  ArduinoSerial.print(toText((int)HempyBucket1Response1Received.HempyState));
  ArduinoSerial.print(F("\",\"P1\":\""));
  ArduinoSerial.print(toText((int)HempyBucket1Response1Received.PumpState));
  ArduinoSerial.print(F("\",\"PS1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command1ToSend.PumpSpeed));
  ArduinoSerial.print(F("\",\"PT1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command1ToSend.PumpTimeOut));
  ArduinoSerial.print(F("\",\"D1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command1ToSend.DrainWaitTime));
  ArduinoSerial.print(F("\",\"WB1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Response1Received.WeightB));
  ArduinoSerial.print(F("\",\"DW1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Response1Received.DryWeight));
  ArduinoSerial.print(F("\",\"WW1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Response1Received.WetWeight));
  ArduinoSerial.print(F("\",\"WI1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command2ToSend.WateringIncrement));
  ArduinoSerial.print(F("\",\"SW1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command2ToSend.StartWeight));
  ArduinoSerial.print(F("\",\"MW1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command2ToSend.MaxWeight));
  ArduinoSerial.print(F("\",\"ET1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command2ToSend.EvaporationTarget));
  ArduinoSerial.print(F("\",\"OT1\":\""));
  ArduinoSerial.print(toText(HempyBucket1Command2ToSend.DrainTargetWeight));
  ArduinoSerial.println(F("\"}}"));

  ArduinoSerial.print(F("{\""));
  ArduinoSerial.print((const __FlashStringHelper*)Name); // use ArduinoSerial.print(Name) if Name is in RAM
  ArduinoSerial.print(F("_B2\":{\"H2\":\""));
  ArduinoSerial.print(toText((int)HempyBucket2Response1Received.HempyState));
  ArduinoSerial.print(F("\",\"P2\":\""));
  ArduinoSerial.print(toText((int)HempyBucket2Response1Received.PumpState));
  ArduinoSerial.print(F("\",\"PS2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command1ToSend.PumpSpeed));
  ArduinoSerial.print(F("\",\"PT2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command1ToSend.PumpTimeOut));
  ArduinoSerial.print(F("\",\"D2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command1ToSend.DrainWaitTime));
  ArduinoSerial.print(F("\",\"WB2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Response1Received.WeightB));
  ArduinoSerial.print(F("\",\"DW2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Response1Received.DryWeight));
  ArduinoSerial.print(F("\",\"WW2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Response1Received.WetWeight));
  ArduinoSerial.print(F("\",\"WI2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command2ToSend.WateringIncrement));
  ArduinoSerial.print(F("\",\"SW2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command2ToSend.StartWeight));
  ArduinoSerial.print(F("\",\"MW2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command2ToSend.MaxWeight));
  ArduinoSerial.print(F("\",\"ET2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command2ToSend.EvaporationTarget));
  ArduinoSerial.print(F("\",\"OT2\":\""));
  ArduinoSerial.print(toText(HempyBucket2Command2ToSend.DrainTargetWeight));
  ArduinoSerial.println(F("\"}}"));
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
      Parent->addToLog(F("B1 watering"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1Off")) == 0)
    {
      HempyBucket1Command1ToSend.StopWatering = true;
      Parent->addToLog(F("B1 stop watering"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1Dis")) == 0)
    {
      HempyBucket1Command1ToSend.Disable = true;
      Parent->addToLog(F("B1 disabled"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1TareB")) == 0)
    {
      HempyBucket1Command1ToSend.TareWeightB = true;
      Parent->addToLog(F("B1 scale tare"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1TareDW")) == 0)
    {
      HempyBucket1Command1ToSend.TareWeightDW = true;
      Parent->addToLog(F("B1 Dry/Wet tare"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1WI")) == 0)
    {
      DefaultSettings->WateringIncrement_B1 = toFloat(Data);
      Parent->addToLog(F("B1 watering increment set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1SW")) == 0)
    {
      DefaultSettings->StartWeight_B1 = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1MW")) == 0)
    {
      DefaultSettings->MaxWeight_B1 = toFloat(Data);
      Parent->addToLog(F("B1 weight limits set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1DT")) == 0)
    {
      DefaultSettings->DrainTargetWeight_B1 = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1ET")) == 0)
    {
      DefaultSettings->EvaporationTarget_B1 = toFloat(Data);
      Parent->addToLog(F("B1 targets updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1PS")) == 0)
    {
      DefaultSettings->PumpSpeed_B1 = toInt(Data);
      Parent->addToLog(F("B1 pump speed set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1T")) == 0)
    {
      DefaultSettings->PumpTimeOut_B1 = toInt(Data);
      Parent->addToLog(F("B1 pump timeout set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B1D")) == 0)
    {
      DefaultSettings->DrainWaitTime_B1 = toInt(Data);
      Parent->addToLog(F("B1 drain wait set"), false);
    }
    // Bucket2
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2On")) == 0)
    {
      HempyBucket2Command1ToSend.StartWatering = true;
      Parent->addToLog(F("B2 watering"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2Off")) == 0)
    {
      HempyBucket2Command1ToSend.StopWatering = true;
      Parent->addToLog(F("B2 stop watering"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2Dis")) == 0)
    {
      HempyBucket2Command1ToSend.Disable = true;
      Parent->addToLog(F("B2 disabled"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2TareB")) == 0)
    {
      HempyBucket2Command1ToSend.TareWeightB = true;
      Parent->addToLog(F("B2 scale tare"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2TareDW")) == 0)
    {
      HempyBucket2Command1ToSend.TareWeightDW = true;
      Parent->addToLog(F("B2 Dry/Wet tare"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2WI")) == 0)
    {
      DefaultSettings->WateringIncrement_B2 = toFloat(Data);
      Parent->addToLog(F("B2 watering increment set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2SW")) == 0)
    {
      DefaultSettings->StartWeight_B2 = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2MW")) == 0)
    {
      DefaultSettings->MaxWeight_B2 = toFloat(Data);
      Parent->addToLog(F("B2 weight limits set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2DT")) == 0)
    {
      DefaultSettings->DrainTargetWeight_B2 = toFloat(Data);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2ET")) == 0)
    {
      DefaultSettings->EvaporationTarget_B2 = toFloat(Data);
      Parent->addToLog(F("B2 targets updated"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2PS")) == 0)
    {
      DefaultSettings->PumpSpeed_B2 = toInt(Data);
      Parent->addToLog(F("B2 pump speed set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2T")) == 0)
    {
      DefaultSettings->PumpTimeOut_B2 = toInt(Data);
      Parent->addToLog(F("B2 pump timeout set"), false);
    }
    else if (strcmp_P(ShortMessage, (PGM_P)F("B2D")) == 0)
    {
      DefaultSettings->DrainWaitTime_B2 = toInt(Data);
      Parent->addToLog(F("B2 drain wait set"), false);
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
  if (Parent->SerialReportWireless && Debug)
  {
    logToSerials(F("Message exchange finished"), true, 1);
  }
}

HempyMessages HempyModule_Web::sendCommand(void *CommandToSend)
{
  HempyMessages SequenceIDToSend = ((HempyCommonTemplate *)CommandToSend)->SequenceID;
  HempyMessages ReceivedSequenceID = NULL;
  if (Parent->SerialReportWireless)
  {
    logToSerials(F("Sending:"), false, 1);
    logToSerials(toText_hempySequenceID(SequenceIDToSend), false, 1);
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
      if (Parent->SerialReportWireless)
      {
        logToSerials(F("; Response:"), false, 1);
        logToSerials(toText_hempySequenceID(ReceivedSequenceID), false, 1);
        logToSerials(F("; Data:"), false, 1);
      }

      switch (ReceivedSequenceID)
      {
      case HempyMessages::HempyModuleResponse1:
        memcpy(&HempyModuleResponse1Received, ReceivedResponse, sizeof(struct HempyModuleResponse));
        if (Parent->SerialReportWireless)
        {
          logToSerials(HempyModuleResponse1Received.Status, true, 1);
        }
        break;
      case HempyMessages::HempyBucket1Response1:
        memcpy(&HempyBucket1Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Parent->SerialReportWireless)
        {
          logToSerials(HempyBucket1Response1Received.ConfirmDisable, false, 1);
          logToSerials(HempyBucket1Response1Received.ConfirmStartWatering, false, 1);
          logToSerials(HempyBucket1Response1Received.ConfirmStopWatering, false, 1);
          logToSerials(HempyBucket1Response1Received.ConfirmTareWeightB, false, 1);
          logToSerials(HempyBucket1Response1Received.ConfirmTareWeightDW, false, 1);
          logToSerials(toText((int)HempyBucket1Response1Received.HempyState), false, 1);
          logToSerials(toText((int)HempyBucket1Response1Received.PumpState), false, 1);
          logToSerials(HempyBucket1Response1Received.WeightB, false, 1);
          logToSerials(HempyBucket1Response1Received.DryWeight, false, 1);
          logToSerials(HempyBucket1Response1Received.WetWeight, true, 1);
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
        if (Parent->SerialReportWireless)
        {
          logToSerials(F("-"), true, 1); ///< HempyBucket1Response2 messages does not have any data
        }
        break;
      case HempyMessages::HempyBucket2Response1:
        memcpy(&HempyBucket2Response1Received, ReceivedResponse, sizeof(struct HempyBucketResponse1));
        if (Parent->SerialReportWireless)
        {
          logToSerials(HempyBucket2Response1Received.ConfirmDisable, false, 1);
          logToSerials(HempyBucket2Response1Received.ConfirmStartWatering, false, 1);
          logToSerials(HempyBucket2Response1Received.ConfirmStopWatering, false, 1);
          logToSerials(HempyBucket2Response1Received.ConfirmTareWeightB, false, 1);
          logToSerials(HempyBucket2Response1Received.ConfirmTareWeightDW, false, 1);
          logToSerials(toText((int)HempyBucket2Response1Received.HempyState), false, 1);
          logToSerials(toText((int)HempyBucket2Response1Received.PumpState), false, 1);
          logToSerials(HempyBucket2Response1Received.WeightB, false, 1);
          logToSerials(HempyBucket2Response1Received.DryWeight, false, 1);
          logToSerials(HempyBucket2Response1Received.WetWeight, true, 1);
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
        if (Parent->SerialReportWireless)
        {
          logToSerials(F("-"), true, 1); ///< HempyBucket2Response2 messages does not have any data
        }
        break;
      case HempyMessages::HempyReset:
        if (Parent->SerialReportWireless)
        {
          logToSerials(F("-"), true, 1); ///< Reset messages does not have any data
        }
        break;
      default:
        if (Parent->SerialReportWireless)
        {
          logToSerials(F("SequenceID unknown"), true, 1);
        }
        break;
      }
      LastResponseReceived = millis();
    }
    else
    {
      if (Parent->SerialReportWireless)
        logToSerials(F("; Ack received without data"), true, 1); ///< Indicates a communication problem - Make sure to have bypass capacitors across the 3.3V power line and ground powering the nRF24L01+
    }
  }
  else
  {
    if (Parent->SerialReportWireless)
      logToSerials(F("; No response"), true, 1);
    if (millis() - LastResponseReceived > WirelessReceiveTimeout)
    {
      OnlineStatus = false; ///< Comment this out if you have modules that do not return any data
    }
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