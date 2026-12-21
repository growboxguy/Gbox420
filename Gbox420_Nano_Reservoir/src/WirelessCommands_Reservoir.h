/*! \file
 *  \brief     Structs for wireless communication between the Main and the Reservoir module using an nRF24L01+ transceiver
 *  \details   Both modules need to include this. Max 32 bytes can be sent in one message.
 *             The Main module is always the Transmitter, the Reservoir module replies with a pre-cached Acknowledgement (ACK) package.
 *             ReservoirReset starts and ends a multi-message exchange: it makes the Receiver pre-load the ACK for the next message.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "TimeLib.h" // Keeping track of time

/** \brief Sequence IDs of the messages exchanged with the Reservoir module
 *  \details The Main module sends a Command, the Reservoir module answers with the matching Response in the Acknowledgement package.
 */
enum ReservoirMessages : uint8_t
{
   ReservoirModuleCommand1,  ///< Syncs module-level variables: Time, Debug, Serial logging settings
   ReservoirModuleResponse1, ///< Reply to ReservoirModuleCommand1
   ReservoirCommand1,        ///< Command package of the reservoir (see ReservoirCommand)
   ReservoirResponse1,       ///< Reply to ReservoirCommand1 (see ReservoirResponse)
   ReservoirReset            ///< Special command sent at the start and end of a multi-message exchange. Should always be the last
};

/** \brief Converts a Reservoir sequence ID to a short text for logging
 *  \param SequenceID One of the ReservoirMessages values
 *  \return Short code stored in flash (for example "RC1"), "?" for an unknown ID
 */
__attribute__((unused)) static const __FlashStringHelper *toText_reservoirSequenceID(uint8_t SequenceID)
{
   switch (SequenceID)
   {
   case ReservoirMessages::ReservoirModuleCommand1:
      return F("RMC1");
   case ReservoirMessages::ReservoirModuleResponse1:
      return F("RMR1");
   case ReservoirMessages::ReservoirCommand1:
      return F("RC1");
   case ReservoirMessages::ReservoirResponse1:
      return F("RR1");
   case ReservoirMessages::ReservoirReset:
      return F("RR");
   default:
      return F("?");
   }
}

/** \brief Common header shared between Command and Response packages */
struct __attribute__((packed)) ReservoirCommonTemplate
{
   ReservoirMessages SequenceID; ///< Identifies the message type
   /** \brief Constructor
    *  \param SequenceID Identifies the message type */
   ReservoirCommonTemplate(ReservoirMessages SequenceID) : SequenceID(SequenceID) {}
};

/** \brief Module-level command: syncs the time and the logging settings (sequence ID: ReservoirModuleCommand1) */
struct __attribute__((packed)) ReservoirModuleCommand : ReservoirCommonTemplate
{
   /** \brief Constructor
    *  \param SequenceID Identifies the message type */
   ReservoirModuleCommand(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   time_t Time = 0;                         ///< Current time of the Main module
   bool Debug = true;                       ///< Enable extra log messages
   bool Metric = true;                      ///< true - metric units, false - imperial units
   bool SerialReportDate = true;            ///< Include the date in the serial log
   bool SerialReportMemory = true;          ///< Include the free memory in the serial log
   bool SerialReportJSONFriendly = true;    ///< Use a JSON friendly serial log format
   bool SerialReportJSON = true;            ///< Report JSON formatted data on the serial port
   bool SerialReportWireless = true;        ///< Report the wireless communication on the serial port
};

/** \brief Module-level response (sequence ID: ReservoirModuleResponse1) */
struct __attribute__((packed)) ReservoirModuleResponse : ReservoirCommonTemplate
{
   /** \brief Constructor
    *  \param SequenceID Identifies the message type */
   ReservoirModuleResponse(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   bool Status = false; ///< Module status reported back to the Main module
};

/** \brief Command package of the reservoir: scale tare requests (sequence ID: ReservoirCommand1) */
struct __attribute__((packed)) ReservoirCommand : ReservoirCommonTemplate
{
   /** \brief Constructor
    *  \param SequenceID Identifies the message type */
   ReservoirCommand(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   bool TareWeight = false;   ///< Request: tare the reservoir weight scale
   bool TareWeightWR = false; ///< Request: tare the waste reservoir weight scale
};

/** \brief Response package of the reservoir: sensor readings and confirmations (sequence ID: ReservoirResponse1)
 *  \attention The struct is 31 bytes, the maximum is 32!
 */
struct __attribute__((packed)) ReservoirResponse : ReservoirCommonTemplate
{
   /** \brief Constructor
    *  \param SequenceID Identifies the message type */
   ReservoirResponse(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   float PH = 0.0;                    ///< pH of the nutrient solution
   float TDS = 0.0;                   ///< Total dissolved solids of the nutrient solution
   float Weight = 0.0;                ///< Weight of the reservoir
   float WeightWR = 0.0;              ///< Weight of the waste reservoir
   float WaterTemperature = 0.0;      ///< Temperature of the nutrient solution
   float AirTemperature = 0.0;        ///< Air temperature around the reservoir
   float Humidity = 0.0;              ///< Relative humidity of the air around the reservoir
   bool ConfirmTareWeight = false;    ///< The TareWeight request was accepted and queued
   bool ConfirmTareWeightWR = false;  ///< The TareWeightWR request was accepted and queued
};

static_assert(sizeof(ReservoirModuleCommand) <= 32 && sizeof(ReservoirResponse) <= 32, "Reservoir message exceeds 32 bytes");
static_assert(sizeof(ReservoirMessages) == 1, "Reservoir wire enum must be 1 byte");