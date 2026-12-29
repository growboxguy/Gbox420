/*! \file
 *  \brief     Fan controller with an optional speed relay
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Fan controller with an optional speed relay
  \details One relay switches the fan on/off. A second relay optionally selects the speed; SpeedPin = 0 selects a single-speed fan.
  Both relays are active LOW. Speed: 0 = off, 1 = on/low, 2 = high (two-speed fans only).
  Default settings use FanSettings(onOffPin, state, highSpeed, speedPin = 0).
  State and HighSpeed are explicit; SpeedPin is optional and defaults to 0 for a single-speed fan.
*/
class Fan : virtual public Common
{
public:
  /** \brief Constructor: sets the relay pins and subscribes to the report and one minute refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the fan (state, speed and relay pins) */
  Fan(const __FlashStringHelper *Name, Module *Parent, Settings::FanSettings *DefaultSettings);

  void report() override;         ///< Log the current speed in JSON format
  void refresh_Minute() override; ///< Re-applies the state to the relays

  /** \brief Gets the current fan speed
   *  \return 0 for off, 1 for on/low, 2 for high speed (two-speed fans only) */
  uint8_t fanSpeed();

  /** \brief Gets the current fan speed as text
   *  \return "0", "1" or "2", stored in ShortMessage */
  char *fanSpeedText();

  void TurnOff();      ///< Turns the fan off
  void SetLowSpeed();  ///< Turns the fan on at low speed
  void SetHighSpeed(); ///< Turns the fan on at high speed; single-speed fans simply turn on

protected:
  Module *Parent;        ///< The module this component belongs to
  bool &State;           ///< Reference to the stored setting: true = On
  bool &HighSpeed;       ///< Reference to the stored setting: true = High speed
  uint8_t &OnOffPin;     ///< Relay pin: power
  uint8_t &SpeedPin;     ///< Relay pin: speed; 0 = no speed relay
  void checkFanStatus(); ///< Sets the relays according to State and HighSpeed

private:
  /** \brief Stores the new state, applies it to the relays, logs it and plays a sound
   *  \param NewState     true - On, false - Off
   *  \param NewHighSpeed true - High speed, false - Low speed */
  void setSpeed(bool NewState, bool NewHighSpeed);
};
