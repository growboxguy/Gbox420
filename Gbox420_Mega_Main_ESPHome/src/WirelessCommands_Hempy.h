/**@file*/
///< GrowBoxGuy - https://sites.google.com/site/growboxguy/
///< Structs for wireless communication between the Main and the Hempy module using an nRF24L01+ transceiver
///< Both modules need to include this. Max 32 bytes can be sent in one message.
///< The Main module is always the Transmitter, the Hempy module replies with a pre-cached Acknowledgement (ACK) package.
///< HempyReset starts and ends a multi-message exchange: it makes the Receiver pre-load the ACK for the next message.

#pragma once

#include "TimeLib.h" // Keeping track of time

enum HempyMessages : uint8_t
{
   HempyModuleCommand1, ///< Syncs module-level variables: Time, Debug, Serial logging settings
   HempyModuleResponse1,
   HempyBucket1Command1,
   HempyBucket1Response1,
   HempyBucket1Command2,
   HempyBucket1Response2,
   HempyBucket2Command1,
   HempyBucket2Response1,
   HempyBucket2Command2,
   HempyBucket2Response2,
   HempyReset ///< Special command sent at the start and end of a multi-message exchange. Should always be the last
};

__attribute__((unused)) static const __FlashStringHelper *toText_hempySequenceID(uint8_t SequenceID)
{
   switch (SequenceID)
   {
   case HempyMessages::HempyModuleCommand1:
      return F("HMC1");
   case HempyMessages::HempyModuleResponse1:
      return F("HMR1");
   case HempyMessages::HempyBucket1Command1:
      return F("H1C1");
   case HempyMessages::HempyBucket1Response1:
      return F("H1R1");
   case HempyMessages::HempyBucket1Command2:
      return F("H1C2");
   case HempyMessages::HempyBucket1Response2:
      return F("H1R2");
   case HempyMessages::HempyBucket2Command1:
      return F("H2C1");
   case HempyMessages::HempyBucket2Response1:
      return F("H2R1");
   case HempyMessages::HempyBucket2Command2:
      return F("H2C2");
   case HempyMessages::HempyBucket2Response2:
      return F("H2R2");
   case HempyMessages::HempyReset:
      return F("HR");
   default:
      return F("?");
   }
}

struct __attribute__((packed)) HempyCommonTemplate ///< Shared between Command and Response packages
{
   HempyMessages SequenceID;
   HempyCommonTemplate(HempyMessages SequenceID) : SequenceID(SequenceID) {}
};

struct __attribute__((packed)) HempyModuleCommand : HempyCommonTemplate
{
   HempyModuleCommand(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   time_t Time = 0;
   bool Debug = true;
   bool Metric = true;
   bool SerialReportDate = true;
   bool SerialReportMemory = true;
   bool SerialReportJSONFriendly = true;
   bool SerialReportJSON = true;
   bool SerialReportWireless = true;
};

struct __attribute__((packed)) HempyModuleResponse : HempyCommonTemplate
{
   HempyModuleResponse(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   bool Status = false;
};

struct __attribute__((packed)) HempyBucketCommand1 : HempyCommonTemplate
{
   HempyBucketCommand1(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   uint8_t PumpSpeed = 0;
   uint16_t PumpTimeOut = 0;
   uint16_t DrainWaitTime = 0;
   bool Disable = false; ///< Request flags stay true until the Receiver confirms them
   bool StartWatering = false;
   bool StopWatering = false;
   bool TareWeightB = false;  ///< Tare the bucket weight scale
   bool TareWeightDW = false; ///< Tare the dry/wet weight
};

struct __attribute__((packed)) HempyBucketResponse1 : HempyCommonTemplate
{
   HempyBucketResponse1(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   HempyStates HempyState = HempyStates::DISABLED;
   WaterPumpStates PumpState = WaterPumpStates::DISABLED;
   bool ConfirmDisable = false;
   bool ConfirmStartWatering = false;
   bool ConfirmStopWatering = false;
   bool ConfirmTareWeightB = false;
   bool ConfirmTareWeightDW = false;
   float WeightB = 0.0; ///< Bucket weight
   float DryWeight = 0.0;
   float WetWeight = 0.0;
};

struct __attribute__((packed)) HempyBucketCommand2 : HempyCommonTemplate ///< Did not fit into HempyBucketCommand1
{
   HempyBucketCommand2(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   float StartWeight = 0.0;
   float WateringIncrement = 0.0;
   float EvaporationTarget = 0.0;
   float DrainTargetWeight = 0.0;
   float MaxWeight = 0.0;
};

struct __attribute__((packed)) HempyBucketResponse2 : HempyCommonTemplate ///< Nothing extra to report
{
   HempyBucketResponse2(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
};

static_assert(sizeof(HempyModuleCommand) <= 32 && sizeof(HempyBucketCommand1) <= 32 &&
                  sizeof(HempyBucketResponse1) <= 32 && sizeof(HempyBucketCommand2) <= 32,
              "Hempy message exceeds 32 bytes");
static_assert(sizeof(HempyMessages) == 1 && sizeof(HempyStates) == 1 && sizeof(WaterPumpStates) == 1, "Hempy wire enums must be 1 byte");
