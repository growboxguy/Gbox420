/*! \file
 *  \brief     Aeroponics tote with a pressure tank
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "Switch.h"
#include "Sound.h"
#include "PressureSensor.h"
#include "PressurePump.h"

/**
  \brief Aeroponics tote with a pressure tank
  \details Sprays the roots on a timer (DayInterval / NightInterval) and keeps the tank pressure between MinPressure and MaxPressure.
  State machine (AeroTankStates):
  - DISABLED: no spraying, no tank pressure monitoring. Plants die within hours in this state!
  - IDLE: spray cycle and tank pressure monitoring active
  - SPRAY: the spray solenoid is open for Duration
  - STOPSPRAY: the spray solenoid is closing (SpraySolenoidClosingDelay)
  - RELEASE: the remaining pressure is blown off through the pump bypass
  - REFILL: the pump refills the tank up to MaxPressure
  - DRAIN: the tank is drained through the spray and bypass solenoids
  - MIX: the reservoir is mixed by the pump

  The settings are references to the stored settings: changes are saved to the EEPROM.
  The enabled state (SprayEnabled) is only a local copy: it is not saved, spraying resumes after a reset.
*/
class Aeroponics : public Common
{
public:
  /** \brief Constructor: creates the spray solenoid switch, subscribes to the report and one second refresh queues and starts with a spray if enabled
   *  \param Name                   Name of the instance, stored in flash: F("..")
   *  \param Parent                 The module this component belongs to
   *  \param DefaultSettings        Stored settings of the Aeroponics logic
   *  \param Pump                   The high pressure pump
   *  \param FeedbackPressureSensor Pressure sensor that monitors the tank pressure */
  Aeroponics(const __FlashStringHelper *Name,
             Module *Parent,
             Settings::AeroponicsSettings *DefaultSettings,
             PressurePump *Pump,
             PressureSensor *FeedbackPressureSensor);

  void processTimeCriticalStuff(); ///< Process things that cannot wait or need precise timing: called every 0.1 sec, runs the state machine while spraying
  void refresh_Sec() override;     ///< Runs the state machine
  void report() override;          ///< Log the state and the settings in JSON format

  /** \brief Applies a new state and runs the logic of it
   *  \details A state change is logged. Some states move on to the next state when they are done (SPRAY -> STOPSPRAY -> RELEASE -> IDLE)
   *  \param NewState The state to switch to. Pass the current state to only refresh it */
  void updateState(AeroTankStates NewState);

  /** \brief Start spraying right away
   *  \details Only accepted in the IDLE and DISABLED states (ignored while refilling, draining or mixing).
   *           Re-enables spray cycle when pressed while DISABLED
   *  \param UserRequest true - play a sound */
  void sprayNow(bool UserRequest = false);

  /** \brief Stop spraying
   *  \details Closes the spray solenoid when spraying, otherwise cancels the current refill/drain/mix/release and returns to IDLE.
   *           Re-enables spray cycle when pressed while DISABLED
   *  \param UserRequest true - play a sound */
  void sprayOff(bool UserRequest = false);

  void refillTank();  ///< Recharge the pressure tank
  void drainTank();   ///< Release pressure from the tank
  void startMixing(); ///< Mix the reservoir with the pump

  /** \brief Enables or disables the spray cycle
   *  \param SprayOn true - enable (IDLE state), false - disable (DISABLED state, plants die within hours!) */
  void setSprayOnOff(bool SprayOn);

  char *sprayStateToText(); ///< "ON" / "OFF"

  /** \brief Switches between the day and night spray interval
   *  \param Day true - day interval (lights on), false - night interval */
  void setDayMode(bool Day);

  char *getDayModeText(bool FriendlyFormat = false); ///< Day mode as text: "1"/"0", or "ON"/"OFF" (FriendlyFormat)

  /** \brief Sets the spray time
   *  \param NewDuration Spray time in seconds, 0 and below is ignored */
  void setDuration(float NewDuration);

  float getDuration();                                ///< Returns the spray time in seconds
  char *getDurationText(bool FriendlyFormat = false); ///< Spray time as text, with the "sec" unit when FriendlyFormat is true

  void setDayInterval(uint16_t Interval);                      ///< Spray every X minutes during the day. 0 is ignored
  void setNightInterval(uint16_t Interval);                    ///< Spray every X minutes during the night. 0 is ignored
  char *getDayIntervalText(bool FriendlyFormat = false);       ///< Day interval as text, with the "min" unit when FriendlyFormat is true
  char *getNightIntervalText(bool FriendlyFormat = false);     ///< Night interval as text, with the "min" unit when FriendlyFormat is true
  bool getSprayEnabled();                                      ///< Returns true if the spray cycle is enabled
  char *getSprayEnabledText(bool FriendlyFormat = false);      ///< Spray enabled state as text: "1"/"0", or "ENABLED"/"DISABLED" (FriendlyFormat)
  AeroTankStates getState();                                   ///< Returns the current state
  char *getStateText(bool FriendlyFormat = false);             ///< State as a number, or as a name (FriendlyFormat)
  float getLastSprayPressure();                                ///< Tank pressure at the end of the last spray
  char *getLastSprayPressureText(bool FriendlyFormat = false); ///< Last spray pressure as text, with a unit when FriendlyFormat is true
  void setMinPressure(float Pressure);                         ///< Turn on the pump below this pressure. 0 and below is ignored
  char *getMinPressureText(bool FriendlyFormat = false);       ///< Minimum pressure as text, with a unit when FriendlyFormat is true
  void setMaxPressure(float Pressure);                         ///< Turn off the pump above this pressure. 0 and below is ignored
  char *getMaxPressureText(bool FriendlyFormat = false);       ///< Maximum pressure as text, with a unit when FriendlyFormat is true

  PressurePump *Pump;                     ///< The high pressure pump
  PressureSensor *FeedbackPressureSensor; ///< Pressure sensor that will monitor the spray pressure

private:
  Module *Parent;                              ///< The module this component belongs to
  Switch *SpraySwitch;                         ///< Relay or MOSFET controlling the spray solenoid
  AeroTankStates State = AeroTankStates::IDLE; ///< Stores the current state of the Aeroponics tote
  uint16_t &SpraySolenoidClosingDelay;         ///< (ms) Time required for the solenoid to close
  uint32_t SprayTimer = millis();              ///< Times functions regarding to spraying
  bool SprayEnabled;                           ///< Enable/disable misting. A local copy of the setting: not saved to the EEPROM
  float &Duration;                             ///< Spray time in seconds
  uint16_t &DayInterval;                       ///< Spray every X minutes - With lights ON
  uint16_t &NightInterval;                     ///< Spray every X minutes - With lights OFF
  float &MinPressure;                          ///< Minimum acceptable spray pressure
  float &MaxPressure;                          ///< Maximum allowed pressure
  float LastSprayPressure = 0;                 ///< Tracks the last pressure reading during a spray cycle
  bool DayMode = true;                         ///< Switch between Day and Night spray interval and duration.

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};