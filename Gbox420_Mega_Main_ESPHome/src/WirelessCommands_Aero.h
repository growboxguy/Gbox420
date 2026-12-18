/**@file*/
///< GrowBoxGuy - https://sites.google.com/site/growboxguy/
///< Structs for wireless communication between the Main and the Aero module using an nRF24L01+ transceiver
///< Both modules need to include this. Max 32 bytes can be sent in one message.
///< The Main module is always the Transmitter, the Aero module replies with a pre-cached Acknowledgement (ACK) package.
///< AeroReset starts and ends a multi-message exchange: it makes the Receiver pre-load the ACK for the next message.

#pragma once

#include "TimeLib.h" // Keeping track of time

enum AeroMessages : uint8_t
{
   AeroModuleCommand1, ///< Syncs module-level variables: Time, Debug, Serial logging settings
   AeroModuleResponse1,
   AeroCommand1,
   AeroResponse1,
   AeroCommand2,
   AeroResponse2,
   AeroReset ///< Special command sent at the start and end of a multi-message exchange
};

__attribute__((unused)) static const __FlashStringHelper *toText_aeroSequenceID(uint8_t SequenceID)
{
   switch (SequenceID)
   {
   case AeroMessages::AeroModuleCommand1:
      return F("AMC1");
   case AeroMessages::AeroModuleResponse1:
      return F("AMR1");
   case AeroMessages::AeroCommand1:
      return F("AC1");
   case AeroMessages::AeroResponse1:
      return F("AR1");
   case AeroMessages::AeroCommand2:
      return F("AC2");
   case AeroMessages::AeroResponse2:
      return F("AR2");
   case AeroMessages::AeroReset:
      return F("AR");
   default:
      return F("?");
   }
}

struct __attribute__((packed)) AeroCommonTemplate ///< Shared between Command and Response packages
{
   AeroCommonTemplate(AeroMessages SequenceID) : SequenceID(SequenceID) {}
   AeroMessages SequenceID;
};

struct __attribute__((packed)) AeroModuleCommand : AeroCommonTemplate
{
   AeroModuleCommand(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   time_t Time = 0;
   bool Debug = true;
   bool Metric = true;
   bool SerialReportDate = true;
   bool SerialReportMemory = true;
   bool SerialReportJSONFriendly = true;
   bool SerialReportJSON = true;
   bool SerialReportWireless = true;
};

struct __attribute__((packed)) AeroModuleResponse : AeroCommonTemplate
{
   AeroModuleResponse(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool Status = false;
};

struct __attribute__((packed)) AeroCommand_P1 : AeroCommonTemplate
{
   AeroCommand_P1(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool DayMode = true;
   bool SprayEnabled = false;
   bool SprayDisabled = false;
   bool SprayNow = false;
   bool SprayOff = false;
   float Duration = 0.0;
   int DayInterval = 0;
   int NightInterval = 0;
   float MinPressure = 0.0;
   float MaxPressure = 0.0;
};

struct __attribute__((packed)) AeroResponse_P1 : AeroCommonTemplate
{
   AeroResponse_P1(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool ConfirmSprayEnabled = false;
   bool ConfirmSprayDisabled = false;
   bool ConfirmSprayNow = false;
   bool ConfirmSprayOff = false;
   uint8_t AeroState = 0;
   bool PressureTankPresent = false;
   bool SprayEnabled = false;
   float Pressure = 0.0;
   PressurePumpStates PumpState = PressurePumpStates::DISABLED;
   float LastSprayPressure = 0.0; ///< Used only without a pressure tank
   float Weight = 0.0;
};

struct __attribute__((packed)) AeroCommand_P2 : AeroCommonTemplate
{
   AeroCommand_P2(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool PumpOn = false;
   bool PumpOff = false;
   bool PumpDisable = false;
   bool MixReservoir = false;
   bool RefillPressureTank = false;
   bool DrainPressureTank = false;
   bool TareWeight = false;
   uint8_t PumpSpeed = 0;
   int PumpPrimingTime = 0;
   uint16_t PumpTimeOut = 0;
};

struct __attribute__((packed)) AeroResponse_P2 : AeroCommonTemplate
{
   AeroResponse_P2(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool ConfirmPumpOn = false;
   bool ConfirmPumpOff = false;
   bool ConfirmPumpDisable = false;
   bool ConfirmMixReservoir = false;
   bool ConfirmRefillPressureTank = false;
   bool ConfirmDrainPressureTank = false;
   bool ConfirmTareWeight = false;
};

static_assert(sizeof(AeroModuleCommand) <= 32 && sizeof(AeroCommand_P1) <= 32 && sizeof(AeroResponse_P1) <= 32 &&
                  sizeof(AeroCommand_P2) <= 32 && sizeof(AeroResponse_P2) <= 32,
              "Aero message exceeds 32 bytes");
static_assert(sizeof(AeroMessages) == 1 && sizeof(PressurePumpStates) == 1, "Aero wire enums must be 1 byte");
