/*! \file
 *  \brief     On/Off air pump controlled by a relay
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief On/Off air pump controlled by a relay
  \details The relay is active LOW. The state is stored in the module settings.
*/
class AirPump : virtual public Common
{
public:
  /** \brief Constructor: sets the relay pin and subscribes to the report and one minute refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the pump (state and relay pin) */
  AirPump(const __FlashStringHelper *Name, Module *Parent, Settings::AirPumpSettings *DefaultSettings);

  void report() override;         ///< Log the current state in JSON format
  void refresh_Minute() override; ///< Re-applies the state to the relay
  void TurnOn();                  ///< Turns the pump on
  void TurnOff();                 ///< Turns the pump off

  /** \brief Turns the pump on or off, plays a sound and logs the change
   *  \param NewState true - On, false - Off */
  void setState(bool NewState);

  /** \brief Gets the pump state
   *  \return true if the pump is on, false otherwise */
  bool getState();

  /** \brief Gets the pump state as text
   *  \return "ON" or "OFF", stored in ShortMessage */
  char *getStateText();

protected:
  Module *Parent;     ///< The module this component belongs to
  bool &State;        ///< Reference to the stored setting: true = On
  uint8_t &Pin;       ///< Relay pin
  void checkStatus(); ///< Sets the relay according to State
};