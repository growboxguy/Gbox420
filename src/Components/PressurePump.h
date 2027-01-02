/*! \file
 *  \brief     High pressure pump with a bypass solenoid
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"
#include "Sound.h"
#include "Switch_PWM.h"

/**
  \brief High pressure diaphragm pump with PWM speed control and a bypass solenoid
  \details State machine (PressurePumpStates):
  - DISABLED: the pump will not start
  - IDLE: ready, pump and bypass are off
  - PRIMING: pump on with the bypass open, removes air bubbles from the intake side (PrimingTime)
  - RUNNING: pump on with the bypass closed, builds pressure. Stopped by the caller or by the PumpTimeOut safety limit
  - BLOWOFF: pump off with the bypass open, releases the pressure from the discharge side (BlowOffTime)
  - BYPASSOPEN: pump off with the bypass kept open (BypassSolenoidMaxOpenTime at most)
  - BYPASSCLOSE: bypass closing, waits BypassSolenoidClosingDelay, then goes to IDLE (or DISABLED)
  - MIX: pump on with the bypass open, mixes the reservoir until PumpTimeOut

  The settings are references to the stored settings: changes update the in-memory settings and are saved to the EEPROM at the next one-minute refresh.
*/
class PressurePump : virtual public Common
{
public:
  /** \brief Constructor: creates the pump and bypass switches and subscribes to the report and one second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the pump (pins, timings, speed) */
  PressurePump(const __FlashStringHelper *Name, Module *Parent, Settings::PressurePumpSettings *DefaultSettings);

  void report() override;      ///< Log the state, the timeout and the priming time in JSON format
  void refresh_Sec() override; ///< Runs the timers of the state machine

  /** \brief Applies a new state and runs the logic of it
   *  \details A state change is logged and restarts the state timer. The timed states (PRIMING, RUNNING..) move on to the next state when their time is up
   *  \param NewState The state to switch to. Pass the current state to only refresh it */
  void updateState(PressurePumpStates NewState);

  /** \brief Refreshes the current state and checks its timer */
  void updateState();

  /** \brief Sets the motor speed
   *  \param DutyCycle PWM duty cycle in percent (0-100). Needs a MOSFET based relay! */
  void setSpeed(uint8_t DutyCycle);

  /** \brief Turn the pump ON: starts with PRIMING, then RUNNING
   *  \param ResetState true - re-enable the pump if it was disabled (for example after a timeout) */
  void startPump(bool ResetState = false);

  /** \brief Turn the pump OFF: blows off the pressure and closes the bypass
   *  \param ResetState true - also re-enables a disabled pump */
  void stopPump(bool ResetState = false);

  /** \brief Disables the pump and keeps it off until it is re-enabled */
  void disablePump();

  /** \brief Mixes the nutrient reservoir with the pump and bypass solenoid
   *  \details Runs until the pump timeout. */
  void startMixing();

  /** \brief Opens the bypass solenoid
   *  \param KeepOpen false - opens the bypass for a short period to blow off the pressure, true - keeps it open up to BypassSolenoidMaxOpenTime */
  void turnBypassOn(bool KeepOpen = false);

  /** \brief Closes the bypass solenoid */
  void turnBypassOff();

  /** \brief Releases pressure from the pump discharge side
   *  \details Opens the bypass for BlowOffTime. */
  void startBlowOff();

  /** \brief Returns the current pump state
   *  \return Current PressurePumpStates value */
  PressurePumpStates getState();

  /** \brief Returns the pump state as text
   *  \param FriendlyFormat true - state name, false - state number
   *  \return Pointer to a shared text buffer */
  char *getStateText(bool FriendlyFormat = false);

  /** \brief Returns whether the pump is enabled
   *  \return true when enabled, false when disabled */
  bool getEnabledState();

  /** \brief Sets the maximum time the pump is allowed to run
   *  \param NewTime Timeout in seconds, 0 is ignored */
  void setTimeOut(uint16_t NewTime);

  /** \brief Returns the pump timeout
   *  \return Timeout in seconds */
  int getTimeOut();

  /** \brief Returns the pump timeout as text
   *  \param FriendlyFormat true - with the "sec" unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getTimeOutText(bool FriendlyFormat = false);

  /** \brief Sets how long the bypass stays open when the pump starts
   *  \param NewTime Priming time in seconds, 0 is ignored */
  void setPrimingTime(uint16_t NewTime);

  /** \brief Returns the priming time
   *  \return Priming time in seconds */
  int getPrimingTime();

  /** \brief Returns the priming time as text
   *  \param FriendlyFormat true - with the "sec" unit, false - number only
   *  \return Pointer to a shared text buffer */
  char *getPrimingTimeText(bool FriendlyFormat = false);

  uint32_t PumpTimer = millis(); ///< Time the current state started, used for state runtime tracking - https://www.arduino.cc/reference/en/language/functions/time/millis/

private:
  PressurePumpStates State = PressurePumpStates::IDLE; ///< Current state of the pump

protected:
  Module *Parent;                       ///< The module this component belongs to
  Switch_PWM *PumpSwitch;               ///< The PWM switch driving the pump
  Switch *BypassSwitch;                 ///< The switch driving the bypass solenoid
  bool &PumpEnabled;                    ///< Enable/disable pump. false= Block running the pump
  uint8_t &Speed;                       ///< Reference to the stored PWM speed of the motor (!!!Needs a MOSFET based relay!!!)
  uint16_t &PumpTimeOut;                ///< Max pump run time in seconds
  uint16_t &BypassSolenoidMaxOpenTime;  ///< (sec) Max time the bypass can stay open
  uint16_t &BypassSolenoidClosingDelay; ///< (ms) How long it takes for the solenoid to close
  uint16_t &PrimingTime;                ///< (sec) For how long to keep the bypass solenoid on when starting the pump - Remove air bubbles from pump intake side
  uint16_t &BlowOffTime;                ///< (sec) For how long to open the bypass solenoid on after turning the pump off - Release pressure from pump discharge side

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};
