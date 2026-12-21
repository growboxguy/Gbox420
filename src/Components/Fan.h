/*! \file
 *  \brief     Two speed fan controlled by two relays
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */
 
#pragma once
 
#include "420Common.h"
#include "420Module.h"
 
/**
  \brief Two speed fan controlled by two relays
  \details One relay switches the fan on/off, the other selects the speed. Both are active LOW.
  Speed: 0 = off, 1 = low, 2 = high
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
   *  \return 0 for off, 1 for low speed, 2 for high speed */
  uint8_t fanSpeed();

  /** \brief Gets the current fan speed as text
   *  \return "0", "1" or "2", stored in ShortMessage */
  char *fanSpeedText();

  void TurnOff();      ///< Turns the fan off
  void SetLowSpeed();  ///< Turns the fan on at low speed
  void SetHighSpeed(); ///< Turns the fan on at high speed

protected:
  Module *Parent;        ///< The module this component belongs to
  bool &State;           ///< Reference to the stored setting: true = On
  bool &HighSpeed;       ///< Reference to the stored setting: true = High speed
  uint8_t &OnOffPin;     ///< Relay pin: power
  uint8_t &SpeedPin;     ///< Relay pin: speed
  void checkFanStatus(); ///< Sets the relays according to State and HighSpeed
 
private:
  /** \brief Stores the new state, applies it to the relays, logs it and plays a sound
   *  \param NewState     true - On, false - Off
   *  \param NewHighSpeed true - High speed, false - Low speed */
  void setSpeed(bool NewState, bool NewHighSpeed);
};
 