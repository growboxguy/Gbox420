/*! \file
 *  \brief     Structs for wireless communication between the Main and the Aero module using an nRF24L01+ transceiver
 *  \details   Both modules need to include this. Max 32 bytes can be sent in one message.
 *             The Main module is always the Transmitter, the Aero module replies with a pre-cached Acknowledgement (ACK) package.
 *             AeroReset starts or resets a multi-message exchange: it makes the Receiver pre-load the first response.
 *  \note      Requires the PressurePumpStates enum from Helpers.h to be included before this file.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "TimeLib.h" // Keeping track of time

/** \brief Sequence IDs of the messages exchanged with the Aero module
 *  \details The Main module sends a Command, the Aero module answers with the matching Response in the Acknowledgement package.
 */
enum AeroMessages : uint8_t
{
   AeroModuleCommand1,  ///< Syncs module-level variables: Time, Debug, Serial logging settings
   AeroModuleResponse1, ///< Reply to AeroModuleCommand1
   AeroCommand1,        ///< First command package of the aeroponics controller (see AeroCommand_P1)
   AeroResponse1,       ///< Reply to AeroCommand1 (see AeroResponse_P1)
   AeroCommand2,        ///< Second command package of the aeroponics controller (see AeroCommand_P2)
   AeroResponse2,       ///< Reply to AeroCommand2 (see AeroResponse_P2)
   AeroReset            ///< Special command used to start or reset a multi-message exchange
};

/** \brief Converts an Aero sequence ID to a short text for logging
 *  \param SequenceID One of the AeroMessages values
 *  \return Short code stored in flash (for example "AC1"), "?" for an unknown ID
 */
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

/** \brief Common header shared between Command and Response packages */
struct __attribute__((packed)) AeroCommonTemplate
{
   /** \brief Constructs a common message header
    *  \param SequenceID Identifies the message type
    */
   AeroCommonTemplate(AeroMessages SequenceID) : SequenceID(SequenceID) {}
   AeroMessages SequenceID; ///< Identifies the message type
};

/** \brief Module-level command: syncs the time and the logging settings (sequence ID: AeroModuleCommand1) */
struct __attribute__((packed)) AeroModuleCommand : AeroCommonTemplate
{
   /** \brief Constructs a module-level command
    *  \param SequenceID Identifies the message type
    */
   AeroModuleCommand(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   time_t Time = 0;                      ///< Current time of the Main module
   bool Debug = true;                    ///< Enable extra log messages
   bool Metric = true;                   ///< true - metric units, false - imperial units
   bool SerialReportDate = true;         ///< Serial-reporting option synchronized from the Main module
   bool SerialReportMemory = true;       ///< Serial-reporting option synchronized from the Main module
   bool SerialReportJSONFriendly = true; ///< Serial-reporting option carried in the module command; unused by the Nano logging code
   bool SerialReportJSON = true;         ///< Serial-reporting option carried in the module command; unused by the Nano logging code
   bool SerialReportWireless = true;     ///< Enable/disable wireless communication logging on the serial port
};

/** \brief Module-level response (sequence ID: AeroModuleResponse1) */
struct __attribute__((packed)) AeroModuleResponse : AeroCommonTemplate
{
   /** \brief Constructs a module-level response
    *  \param SequenceID Identifies the message type
    */
   AeroModuleResponse(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool Status = false; ///< Module status reported back to the Main module
};

/** \brief First command package of the aeroponics controller: spray schedule and pressure limits (sequence ID: AeroCommand1) */
struct __attribute__((packed)) AeroCommand_P1 : AeroCommonTemplate
{
   /** \brief Constructs the first Aeroponics command
    *  \param SequenceID Identifies the message type
    */
   AeroCommand_P1(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool DayMode = true;        ///< true - use the day spray interval, false - use the night spray interval
   bool SprayEnabled = false;  ///< Request: enable spraying
   bool SprayDisabled = false; ///< Request: disable spraying
   bool SprayNow = false;      ///< Request: start a spray immediately
   bool SprayOff = false;      ///< Request: stop the spray
   float Duration = 0.0;       ///< (sec) Duration of a spray
   int DayInterval = 0;        ///< (min) Time between sprays during the day
   int NightInterval = 0;      ///< (min) Time between sprays during the night
   float MinPressure = 0.0;    ///< (bar/psi) Pressure at which the pump starts refilling the tank
   float MaxPressure = 0.0;    ///< (bar/psi) Pressure at which the pump stops
};

/** \brief First response package of the aeroponics controller: confirmations and sensor readings (sequence ID: AeroResponse1) */
struct __attribute__((packed)) AeroResponse_P1 : AeroCommonTemplate
{
   /** \brief Constructs the first Aeroponics response
    *  \param SequenceID Identifies the message type
    */
   AeroResponse_P1(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool ConfirmSprayEnabled = false;                            ///< Confirmation that the SprayEnabled request was processed
   bool ConfirmSprayDisabled = false;                           ///< Confirmation that the SprayDisabled request was processed
   bool ConfirmSprayNow = false;                                ///< Confirmation that the SprayNow request was processed
   bool ConfirmSprayOff = false;                                ///< Confirmation that the SprayOff request was processed
   uint8_t AeroState = 0;                                       ///< Current state of the controller (AeroTankStates or AeroNoTankStates)
   bool SprayEnabled = false;                                   ///< Current spray enabled setting of the Aero module
   float Pressure = 0.0;                                        ///< (bar/psi) Current tank pressure
   PressurePumpStates PumpState = PressurePumpStates::DISABLED; ///< Current state of the pressure pump
   float LastSprayPressure = 0.0;                               ///< (bar/psi) Tank pressure at the end of the last spray
   float Weight = 0.0;                                          ///< Weight of the reservoir in the scale's calibrated units
};

/** \brief Second command package of the aeroponics controller: pump control (sequence ID: AeroCommand2) */
struct __attribute__((packed)) AeroCommand_P2 : AeroCommonTemplate
{
   /** \brief Constructs the second Aeroponics command
    *  \param SequenceID Identifies the message type
    */
   AeroCommand_P2(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool PumpOn = false;             ///< Request: turn the pump on
   bool PumpOff = false;            ///< Request: turn the pump off
   bool PumpDisable = false;        ///< Request: disable the pump
   bool MixReservoir = false;       ///< Request: mix the reservoir
   bool RefillPressureTank = false; ///< Request: refill the pressure tank
   bool DrainPressureTank = false;  ///< Request: drain the pressure tank
   bool TareWeight = false;         ///< Request: tare the weight scale
   uint8_t PumpSpeed = 0;           ///< (%) Pump speed setting
   int PumpPrimingTime = 0;         ///< (sec) Time the pump spends priming
   uint16_t PumpTimeOut = 0;        ///< (sec) Maximum time the pump is allowed to run
};

/** \brief Second response package of the aeroponics controller: confirmations (sequence ID: AeroResponse2) */
struct __attribute__((packed)) AeroResponse_P2 : AeroCommonTemplate
{
   /** \brief Constructs the second Aeroponics response
    *  \param SequenceID Identifies the message type
    */
   AeroResponse_P2(AeroMessages SequenceID) : AeroCommonTemplate(SequenceID) {}
   bool ConfirmPumpOn = false;             ///< Confirmation that the PumpOn request was processed
   bool ConfirmPumpOff = false;            ///< Confirmation that the PumpOff request was processed
   bool ConfirmPumpDisable = false;        ///< Confirmation that the PumpDisable request was processed
   bool ConfirmMixReservoir = false;       ///< Confirmation that the MixReservoir request was processed
   bool ConfirmRefillPressureTank = false; ///< Confirmation that the RefillPressureTank request was processed
   bool ConfirmDrainPressureTank = false;  ///< Confirmation that the DrainPressureTank request was processed
   bool ConfirmTareWeight = false;         ///< Confirmation that the TareWeight request was processed
};

static_assert(sizeof(AeroModuleCommand) <= 32 && sizeof(AeroCommand_P1) <= 32 && sizeof(AeroResponse_P1) <= 32 &&
                  sizeof(AeroCommand_P2) <= 32 && sizeof(AeroResponse_P2) <= 32,
              "Aero message exceeds 32 bytes");
static_assert(sizeof(AeroMessages) == 1 && sizeof(PressurePumpStates) == 1, "Aero wire enums must be 1 byte");