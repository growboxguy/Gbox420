#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Light controlled by a relay, with PWM dimming, timer and temporary dimming
  \details The relay is active LOW. Settings are stored in the module settings.
*/
class Lights : virtual public Common
{
public:
  Lights(const __FlashStringHelper *Name, Module *Parent, Settings::LightsSettings *DefaultSettings);

  void report() override;
  void refresh_Sec() override; ///< Handles the dimming timeout, the timer and the relay

  void setBrightness(int NewBrightness, bool LogThis, bool StoreSetting); ///< 0-100%, other values are limited
  void setLightOnOff(bool NewStatus, bool LogThis, bool Silent = false);
  void dimLightsOnOff();                ///< Temporarily dim the lights while working on the plants
  void setDimDuration(int NewDuration); ///< Length of the temporary dimming in minutes, limited to 1-255

  void setTimerOnOff(bool TimerState);
  void setOnTime(const char *OnTime);   ///< Format: hhmm (24h), example: 0420. Invalid input is ignored
  void setOnHour(int NewHour);          ///< Limited to 0-23
  void setOnMinute(int NewMinute);      ///< Limited to 0-59
  void setOffTime(const char *OffTime); ///< Format: hhmm (24h), example: 1620. Invalid input is ignored
  void setOffHour(int NewHour);         ///< Limited to 0-23
  void setOffMinute(int NewMinute);     ///< Limited to 0-59

  bool getStatus();
  bool getDimmed();
  int getBrightness();
  char *getBrightnessText();
  char *getCurrentBrightnessText(); ///< 0 when the light is off
  char *getTimerOnOffText();
  char *getStatusText();
  char *getStateText();
  char *getOnTimeText();
  char *getOffTimeText();

  uint8_t &OnHour;     ///< Timer: ON hour
  uint8_t &OnMinute;   ///< Timer: ON minute
  uint8_t &OffHour;    ///< Timer: OFF hour
  uint8_t &OffMinute;  ///< Timer: OFF minute
  uint8_t &Brightness; ///< Target light intensity, 0-100%

protected:
  Module *Parent;
  uint8_t &RelayPin;        ///< Pin controlling the AC relay
  uint8_t &DimmingPin;      ///< PWM pin, drives the dimming optocoupler
  uint8_t &DimmingLimit;    ///< Lowest dimming level of the LED driver (%)
  uint8_t &DimmingDuration; ///< Timeout of temporary dimming (minutes)
  bool &Status;             ///< Lights ON or OFF
  bool &TimerEnabled;

  bool Dimmed = false;       ///< Temporary dimming active
  uint32_t DimmingTimer = 0; ///< When temporary dimming started

  void checkTimer();  ///< Switches the light according to the timer
  void updateRelay(); ///< Sets the relay according to Status and Dimmed

private:
  void playSound(bool On);
};
