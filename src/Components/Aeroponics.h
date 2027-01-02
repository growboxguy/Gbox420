/*! \file
 *  \brief     Aeroponics tote with a pressure tank
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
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

  The settings are references to the stored settings: changes update the in-memory settings and are saved to the EEPROM at the next one-minute refresh.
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

  /** \brief Returns to IDLE when the spray cycle is enabled, otherwise to DISABLED
   *  \details Used when a refill, drain, mix or blow-off finishes. A disabled spray cycle must stay disabled. */
  void resumeState();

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

  /** \brief Recharge the pressure tank
   *  \details Accepted only in the IDLE and DISABLED states. */
  void refillTank();

  /** \brief Release pressure from the tank
   *  \details Accepted only in the IDLE and DISABLED states. */
  void drainTank();

  /** \brief Mix the reservoir with the pump
   *  \details Accepted only in the IDLE and DISABLED states. */
  void startMixing();

  /** \brief Enables or disables the spray cycle
   *  \param SprayOn true - enable (IDLE state), false - disable (DISABLED state, plants die within hours!) */
  void setSprayOnOff(bool SprayOn);

  /** \brief Returns the spray enabled state as text
   *  \return "ON" or "OFF", stored in a shared label buffer */
  char *sprayStateToText();

  /** \brief Switches between the day and night spray interval
   *  \param Day true - day interval (lights on), false - night interval */
  void setDayMode(bool Day);

  /** \brief Returns the day mode as text
   *  \param FriendlyFormat true - "ON"/"OFF", false - "1"/"0"
   *  \return Pointer to a shared text buffer */
  char *getDayModeText(bool FriendlyFormat = false);

  /** \brief Sets the spray time
   *  \param NewDuration Spray time in seconds, 0 and below is ignored */
  void setDuration(float NewDuration);

  /** \brief Returns the spray time
   *  \return Spray time in seconds */
  float getDuration();

  /** \brief Returns the spray time as text
   *  \param FriendlyFormat true - with the "sec" unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getDurationText(bool FriendlyFormat = false);

  /** \brief Sets the day spray interval
   *  \param Interval Spray interval in minutes; 0 is ignored */
  void setDayInterval(uint16_t Interval);

  /** \brief Sets the night spray interval
   *  \param Interval Spray interval in minutes; 0 is ignored */
  void setNightInterval(uint16_t Interval);

  /** \brief Returns the day interval as text
   *  \param FriendlyFormat true - with the "min" unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getDayIntervalText(bool FriendlyFormat = false);

  /** \brief Returns the night interval as text
   *  \param FriendlyFormat true - with the "min" unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getNightIntervalText(bool FriendlyFormat = false);

  /** \brief Returns whether the spray cycle is enabled
   *  \return true if spraying is enabled */
  bool getSprayEnabled();

  /** \brief Returns the spray enabled state as text
   *  \param FriendlyFormat true - "ENABLED"/"DISABLED", false - "1"/"0"
   *  \return Pointer to a shared text buffer */
  char *getSprayEnabledText(bool FriendlyFormat = false);

  /** \brief Returns the current controller state
   *  \return Current AeroTankStates value */
  AeroTankStates getState();

  /** \brief Returns the controller state as text
   *  \param FriendlyFormat true - state name, false - state number
   *  \return Pointer to a shared text buffer */
  char *getStateText(bool FriendlyFormat = false);

  /** \brief Returns the tank pressure at the end of the last spray
   *  \return Pressure in bar (Metric) or psi */
  float getLastSprayPressure();

  /** \brief Returns the last spray pressure as text
   *  \param FriendlyFormat true - with a pressure unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getLastSprayPressureText(bool FriendlyFormat = false);

  /** \brief Sets the pressure below which the pump refills the tank
   *  \param Pressure Minimum pressure; 0 and below is ignored */
  void setMinPressure(float Pressure);

  /** \brief Returns the minimum pressure as text
   *  \param FriendlyFormat true - with a pressure unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getMinPressureText(bool FriendlyFormat = false);

  /** \brief Sets the pressure at which the pump stops refilling the tank
   *  \param Pressure Maximum pressure; 0 and below is ignored */
  void setMaxPressure(float Pressure);

  /** \brief Returns the maximum pressure as text
   *  \param FriendlyFormat true - with a pressure unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getMaxPressureText(bool FriendlyFormat = false);

  PressurePump *Pump;                     ///< The high pressure pump
  PressureSensor *FeedbackPressureSensor; ///< Pressure sensor that will monitor the spray pressure

private:
  Module *Parent;                              ///< The module this component belongs to
  Switch *SpraySwitch;                         ///< Relay or MOSFET controlling the spray solenoid
  AeroTankStates State = AeroTankStates::IDLE; ///< Stores the current state of the Aeroponics tote
  uint16_t &SpraySolenoidClosingDelay;         ///< (ms) Time required for the solenoid to close
  uint32_t SprayTimer = millis();              ///< Times functions regarding to spraying
  bool &SprayEnabled;                          ///< Enable/disable misting. Reference to the stored setting: saved to the EEPROM at the next one-minute refresh
  float &Duration;                             ///< Spray time in seconds
  uint16_t &DayInterval;                       ///< Spray every X minutes - With lights ON
  uint16_t &NightInterval;                     ///< Spray every X minutes - With lights OFF
  float &MinPressure;                          ///< Minimum acceptable spray pressure
  float &MaxPressure;                          ///< Maximum allowed pressure
  float LastSprayPressure = 0;                 ///< Pressure reading captured at the end of the last spray
  bool DayMode = true;                         ///< Selects the day or night spray interval

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};