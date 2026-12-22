/*! \file
 *  \brief     PWM-controlled electronic switch like a MOSFET transistor
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "Switch.h"

/**
  \brief PWM-controlled electronic switch like a MOSFET transistor
  \details The duty cycle (0-100%) is mapped between DutyCycleLowLimit and DutyCycleHighLimit to limit the output range and avoid very low speeds.
  All settings are references to the stored settings. Changes update the in-memory settings but are not
  automatically saved to the EEPROM.
*/
class Switch_PWM : public Switch
{
public:
  /** \brief Constructor: sets the pin to the OFF level first, then enables the output
   *  \param Name               Name of the instance, stored in flash: F("..")
   *  \param Pin                Reference to the stored PWM pin setting
   *  \param DutyCycle          Reference to the stored duty cycle (0-100%) used when the switch is on
   *  \param DutyCycleLowLimit  Reference to the stored lowest duty cycle (%) the switch will use
   *  \param DutyCycleHighLimit Reference to the stored highest duty cycle (%) the switch will use
   *  \param NegativeLogic      Reference to the stored logic setting: true - the output is inverted (LOW is on) */
  Switch_PWM(const __FlashStringHelper *Name, uint8_t &Pin, uint8_t &DutyCycle, uint8_t &DutyCycleLowLimit, uint8_t &DutyCycleHighLimit, bool &NegativeLogic);

  /** \brief Logs the duty cycle in JSON format */
  void report() override;

  /** \brief Sets the duty cycle. A switch that is already on starts using it right away
   *  \param NewDutyCycle 0-100%, higher values are limited to 100 */
  void setDutyCycle(uint8_t NewDutyCycle);

  /** \brief Turns the switch on using the stored duty cycle */
  void turnOn() override;

  /** \brief Turns the switch off and stops the PWM signal */
  void turnOff() override;

  /** \brief Returns the duty cycle
   *  \return Duty cycle in percent (0-100) */
  uint8_t getDutyCycle();

  /** \brief Text representation of the duty cycle
   *  \param FriendlyFormat true - with a % sign, false (default) - number only
   *  \return Pointer to a shared text buffer */
  char *getDutyCycleText(bool FriendlyFormat = false);

protected:
  bool &NegativeLogic;         ///< Reference to the stored logic setting (hides Switch::NegativeLogic)
  uint8_t &Pin;                ///< Reference to the stored PWM pin (hides Switch::Pin)
  uint8_t &DutyCycle;          ///< PWM duty cycle when the switch is on. 100 = always on.
  uint8_t &DutyCycleLowLimit;  ///< Limits the lowest PWM duty cycle when the switch is on.
  uint8_t &DutyCycleHighLimit; ///< Limits the highest PWM duty cycle when the switch is on.
};
