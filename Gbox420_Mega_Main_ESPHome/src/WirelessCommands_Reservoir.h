/**@file*/
///< GrowBoxGuy - https://sites.google.com/site/growboxguy/
///< Structs for wireless communication between the Main and the Reservoir module using an nRF24L01+ transceiver
///< Both modules need to include this. Max 32 bytes can be sent in one message.
///< The Main module is always the Transmitter, the Reservoir module replies with a pre-cached Acknowledgement (ACK) package.
///< ReservoirReset starts and ends a multi-message exchange: it makes the Receiver pre-load the ACK for the next message.

#pragma once

#include "TimeLib.h" // Keeping track of time

enum ReservoirMessages : uint8_t
{
   ReservoirModuleCommand1, ///< Syncs module-level variables: Time, Debug, Serial logging settings
   ReservoirModuleResponse1,
   ReservoirCommand1,
   ReservoirResponse1,
   ReservoirReset ///< Special command sent at the start and end of a multi-message exchange. Should always be the last
};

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

struct __attribute__((packed)) ReservoirCommonTemplate ///< Shared between Command and Response packages
{
   ReservoirMessages SequenceID;
   ReservoirCommonTemplate(ReservoirMessages SequenceID) : SequenceID(SequenceID) {}
};

struct __attribute__((packed)) ReservoirModuleCommand : ReservoirCommonTemplate
{
   ReservoirModuleCommand(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   time_t Time = 0;
   bool Debug = true;
   bool Metric = true;
   bool SerialReportDate = true;
   bool SerialReportMemory = true;
   bool SerialReportJSONFriendly = true;
   bool SerialReportJSON = true;
   bool SerialReportWireless = true;
};

struct __attribute__((packed)) ReservoirModuleResponse : ReservoirCommonTemplate
{
   ReservoirModuleResponse(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   bool Status = false;
};

struct __attribute__((packed)) ReservoirCommand : ReservoirCommonTemplate
{
   ReservoirCommand(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   bool TareWeight = false;
   bool TareWeightWR = false;
};

struct __attribute__((packed)) ReservoirResponse : ReservoirCommonTemplate ///< 31 bytes, max is 32!
{
   ReservoirResponse(ReservoirMessages SequenceID) : ReservoirCommonTemplate(SequenceID) {}
   float PH = 0.0;
   float TDS = 0.0;
   float Weight = 0.0;
   float WeightWR = 0.0;
   float WaterTemperature = 0.0;
   float AirTemperature = 0.0;
   float Humidity = 0.0;
   bool ConfirmTareWeight = false;
   bool ConfirmTareWeightWR = false;
};

static_assert(sizeof(ReservoirModuleCommand) <= 32 && sizeof(ReservoirResponse) <= 32, "Reservoir message exceeds 32 bytes");
static_assert(sizeof(ReservoirMessages) == 1, "Reservoir wire enum must be 1 byte");
