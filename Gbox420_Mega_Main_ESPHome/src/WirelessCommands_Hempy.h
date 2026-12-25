/*! \file
 *  \brief     Structs for wireless communication between the Main and the Hempy module using an nRF24L01+ transceiver
 *  \details   Both modules need to include this. Max 32 bytes can be sent in one message.
 *             The Main module is always the Transmitter, the Hempy module replies with a pre-cached Acknowledgement (ACK) package.
 *             HempyReset starts and ends a multi-message exchange: it makes the Receiver pre-load the ACK for the next message.
 *  \note      Requires the HempyStates and WaterPumpStates enums from Helpers.h to be included before this file.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "TimeLib.h" // Keeping track of time

/** \brief Sequence IDs of the messages exchanged with the Hempy module
 *  \details The Main module sends a Command, the Hempy module answers with the matching Response in the Acknowledgement package.
 */
enum HempyMessages : uint8_t
{
   HempyModuleCommand1,   ///< Syncs module-level variables: Time, Debug, Serial logging settings
   HempyModuleResponse1,  ///< Reply to HempyModuleCommand1
   HempyBucket1Command1,  ///< First command package of Bucket 1 (see HempyBucketCommand1)
   HempyBucket1Response1, ///< Reply to HempyBucket1Command1 (see HempyBucketResponse1)
   HempyBucket1Command2,  ///< Second command package of Bucket 1 (see HempyBucketCommand2)
   HempyBucket1Response2, ///< Reply to HempyBucket1Command2 (see HempyBucketResponse2)
   HempyBucket2Command1,  ///< First command package of Bucket 2 (see HempyBucketCommand1)
   HempyBucket2Response1, ///< Reply to HempyBucket2Command1 (see HempyBucketResponse1)
   HempyBucket2Command2,  ///< Second command package of Bucket 2 (see HempyBucketCommand2)
   HempyBucket2Response2, ///< Reply to HempyBucket2Command2 (see HempyBucketResponse2)
   HempyReset             ///< Special command sent at the start and end of a multi-message exchange. Should always be the last
};

/** \brief Converts a Hempy sequence ID to a short text for logging
 *  \param SequenceID One of the HempyMessages values
 *  \return Short code stored in flash (for example "H1C1"), "?" for an unknown ID
 */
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

/** \brief Common header shared between Command and Response packages */
struct __attribute__((packed)) HempyCommonTemplate
{
   HempyMessages SequenceID; ///< Identifies the message type
   /** \brief Constructs the common message header
    *  \param SequenceID Identifies the message type */
   HempyCommonTemplate(HempyMessages SequenceID) : SequenceID(SequenceID) {}
};

/** \brief Module-level command: syncs the time and the logging settings (sequence ID: HempyModuleCommand1) */
struct __attribute__((packed)) HempyModuleCommand : HempyCommonTemplate
{
   /** \brief Constructs a module-level command
    *  \param SequenceID Identifies the message type */
   HempyModuleCommand(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   time_t Time = 0;                      ///< Current time of the Main module
   bool Debug = true;                    ///< Enable extra log messages
   bool Metric = true;                   ///< true - metric units, false - imperial units
   bool SerialReportDate = true;         ///< Include the date in the serial log
   bool SerialReportMemory = true;       ///< Include the free memory in the serial log
   bool SerialReportJSONFriendly = true; ///< Use a JSON friendly serial log format
   bool SerialReportJSON = true;         ///< Report JSON formatted data on the serial port
   bool SerialReportWireless = true;     ///< Report the wireless communication on the serial port
};

/** \brief Module-level response (sequence ID: HempyModuleResponse1) */
struct __attribute__((packed)) HempyModuleResponse : HempyCommonTemplate
{
   /** \brief Constructs a module-level response
    *  \param SequenceID Identifies the message type */
   HempyModuleResponse(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   bool Status = false; ///< Module status reported back to the Main module
};

/** \brief First command package of a bucket: pump settings and requests (sequence IDs: HempyBucket1Command1, HempyBucket2Command1) */
struct __attribute__((packed)) HempyBucketCommand1 : HempyCommonTemplate
{
   /** \brief Constructs the first bucket command package
    *  \param SequenceID Identifies the message type */
   HempyBucketCommand1(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   uint8_t PumpSpeed = 0;      ///< Pump speed setting
   uint16_t PumpTimeOut = 0;   ///< Maximum time the pump is allowed to run
   uint16_t DrainWaitTime = 0; ///< Time to wait for the excess water to drain after watering
   bool Disable = false;       ///< Request: disable the bucket. Request flags stay true until the Receiver confirms them
   bool StartWatering = false; ///< Request: start watering
   bool StopWatering = false;  ///< Request: stop watering
   bool TareWeightB = false;   ///< Request: tare the bucket weight scale
   bool TareWeightDW = false;  ///< Request: tare the dry/wet weight
};

/** \brief First response package of a bucket: state, confirmations and weights (sequence IDs: HempyBucket1Response1, HempyBucket2Response1) */
struct __attribute__((packed)) HempyBucketResponse1 : HempyCommonTemplate
{
   /** \brief Constructs the first bucket response package
    *  \param SequenceID Identifies the message type */
   HempyBucketResponse1(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   HempyStates HempyState = HempyStates::DISABLED;        ///< Current state of the bucket
   WaterPumpStates PumpState = WaterPumpStates::DISABLED; ///< Current state of the water pump
   bool ConfirmDisable = false;                           ///< The Disable request was received
   bool ConfirmStartWatering = false;                     ///< The StartWatering request was received
   bool ConfirmStopWatering = false;                      ///< The StopWatering request was received
   bool ConfirmTareWeightB = false;                       ///< The TareWeightB request was received
   bool ConfirmTareWeightDW = false;                      ///< The TareWeightDW request was received
   float WeightB = 0.0;                                   ///< Bucket weight
   float DryWeight = 0.0;                                 ///< Weight of the bucket when it is dry
   float WetWeight = 0.0;                                 ///< Weight of the bucket when it is wet
};

/** \brief Second command package of a bucket: watering targets. Did not fit into HempyBucketCommand1 (sequence IDs: HempyBucket1Command2, HempyBucket2Command2) */
struct __attribute__((packed)) HempyBucketCommand2 : HempyCommonTemplate
{
   /** \brief Constructs the second bucket command package
    *  \param SequenceID Identifies the message type */
   HempyBucketCommand2(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
   float StartWeight = 0.0;       ///< Bucket weight at which watering starts
   float WateringIncrement = 0.0; ///< Amount of water added in one watering
   float EvaporationTarget = 0.0; ///< Amount of water that has to evaporate before the next watering
   float DrainTargetWeight = 0.0; ///< Bucket weight to reach after the excess water drained out
   float MaxWeight = 0.0;         ///< Maximum bucket weight, watering stops above it
};

/** \brief Second response package of a bucket. Nothing extra to report (sequence IDs: HempyBucket1Response2, HempyBucket2Response2) */
struct __attribute__((packed)) HempyBucketResponse2 : HempyCommonTemplate
{
   /** \brief Constructs the second bucket response package
    *  \param SequenceID Identifies the message type */
   HempyBucketResponse2(HempyMessages SequenceID) : HempyCommonTemplate(SequenceID) {}
};

static_assert(sizeof(HempyModuleCommand) <= 32 && sizeof(HempyBucketCommand1) <= 32 &&
                  sizeof(HempyBucketResponse1) <= 32 && sizeof(HempyBucketCommand2) <= 32,
              "Hempy message exceeds 32 bytes");
static_assert(sizeof(HempyMessages) == 1 && sizeof(HempyStates) == 1 && sizeof(WaterPumpStates) == 1, "Hempy wire enums must be 1 byte");