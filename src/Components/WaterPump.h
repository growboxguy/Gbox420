/*! \file
 *  \brief     Diaphragm water pump controller
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"
#include "Sound.h"
#include "Switch_PWM.h"

/**
  \brief Diaphragm pump controller with PWM speed control and a safety timeout
  \details States: DISABLED (will not start), IDLE (ready), RUNNING. The pump is stopped and disabled when it runs longer than PumpTimeOut.
  Start, stop and disable can be requested from an interrupt or a slow context with the ...Request() functions: the request is applied at the next one second refresh.
*/
class WaterPump : virtual public Common
{
public:
  /** \brief Constructor: creates the PWM switch and subscribes to the report and one second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the pump (pin, speed, limits, timeout) */
  WaterPump(const __FlashStringHelper *Name, Module *Parent, Settings::WaterPumpSettings *DefaultSettings);

  /** \brief Logs the state and the timeout in JSON format */
  void report() override;

  /** \brief Checks the pump runtime and applies the requested start / stop / disable */
  void refresh_Sec() override;

  /** \brief Applies a new state and runs the logic of it
   *  \details A state change is logged and restarts the state timer. In the RUNNING state the safety timeout is checked
   *  \param NewState The state to switch to. Pass the current state to only refresh it */
  void updateState(WaterPumpStates NewState);

  /** \brief Refreshes the current state (checks the timeout) */
  void updateState();

  /** \brief Sets the motor speed
   *  \param DutyCycle PWM duty cycle in % (0-100). Needs a MOSFET based relay! */
  void setSpeed(uint8_t DutyCycle);

  /** \brief Returns the PWM duty cycle (0-100%) */
  uint8_t getSpeed();

  /**
    \brief Returns the PWM duty cycle as text
    \param FriendlyFormat true - with a % sign, false - number only
    \return Pointer to a shared text buffer
  */
  char *getSpeedText(bool FriendlyFormat);

  /** \brief Request to start the pump, applied at the next refresh */
  void startPumpRequest();

  /** \brief Request to stop the pump, applied at the next refresh */
  void stopPumpRequest();

  /** \brief Request to disable the pump, applied at the next refresh */
  void disablePumpRequest();

  /** \brief Turn the pump ON
   *  \param ResetState true - start even if the pump was disabled (for example after a timeout) */
  void startPump(bool ResetState = false);

  /** \brief Turn the pump OFF
   *  \param ResetState true - also re-enables a disabled pump */
  void stopPump(bool ResetState = false);

  /** \brief Disable the pump: it will not start until it is re-enabled */
  void disablePump();

  /** \brief Returns the current pump state */
  WaterPumpStates getState();

  /**
    \brief Returns the current pump state as text
    \param FriendlyFormat true - state name, false (default) - state number
    \return Pointer to a shared text buffer
  */
  char *getStateText(bool FriendlyFormat = false);

  /** \brief Returns true when the pump is enabled, false when it is disabled */
  bool getEnabledState();

  /** \brief Sets the maximum time the pump is allowed to run
   *  \param NewTime Timeout in seconds, 0 is ignored */
  void setTimeOut(uint16_t NewTime);

  /** \brief Returns the pump timeout in seconds */
  int getTimeOut();

  /**
    \brief Returns the pump timeout as text
    \param FriendlyFormat true - with the "sec" unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getTimeOutText(bool FriendlyFormat = false);

  bool StartPumpRequested = false;   ///< Signals to start pump
  bool StopPumpRequested = false;    ///< Signals to stop pump
  bool DisablePumpRequested = false; ///< Signals to disable pump

private:
  WaterPumpStates State = WaterPumpStates::IDLE; ///< Current state of the pump
  uint32_t StateTimer = millis();                ///< Time the current state started, used for runtime tracking - https://www.arduino.cc/reference/en/language/functions/time/millis/

protected:
  Module *Parent;         ///< The module this component belongs to
  Switch_PWM *PumpSwitch; ///< The PWM switch driving the pump
  bool &PumpEnabled;      ///< Enable/disable pump. false= Block running the pump
  uint8_t &Speed;         ///< Reference to the stored PWM speed of the motor (!!!Needs a MOSFET based relay!!!)
  uint16_t &PumpTimeOut;  ///< Max pump run time in seconds

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};
