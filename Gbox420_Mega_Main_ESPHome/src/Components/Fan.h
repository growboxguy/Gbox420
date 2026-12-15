#pragma once

#include "420Common.h"
#include "420Module.h"

///< Fan controller (2 speed)

class Fan : virtual public Common
{
public:
  Fan(const __FlashStringHelper *Name,
      Module *Parent,
      Settings::FanSettings *DefaultSettings); ///< Keep original constructor signature

  void refresh_Minute();
  void report();
  uint8_t fanSpeed();
  char *fanSpeedText();
  void TurnOff();
  void SetLowSpeed();
  void SetHighSpeed();

private:
protected:
  Module *Parent;
  bool &State;
  bool &HighSpeed;
  uint8_t &OnOffPin;
  uint8_t &SpeedPin;
  void checkFanStatus();
};