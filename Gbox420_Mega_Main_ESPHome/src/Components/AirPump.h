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
  AirPump(const __FlashStringHelper *Name, Module *Parent, Settings::AirPumpSettings *DefaultSettings);

  void report() override;         ///< Log the current state in JSON format
  void refresh_Minute() override; ///< Re-applies the state to the relay
  void TurnOn();
  void TurnOff();
  void setState(bool NewState);
  bool getState();
  char *getStateText();

protected:
  Module *Parent;
  bool &State;        ///< Reference to the stored setting: true = On
  uint8_t &Pin;       ///< Relay pin
  void checkStatus(); ///< Sets the relay according to State
};