/*! \file
 *  \brief     Light controlled by a relay, with PWM dimming, timer and temporary dimming
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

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
  /** \brief Constructor: sets the relay and dimming pins, applies the brightness and subscribes to the report and one second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the lights (pins, timer, brightness, dimming) */
  Lights(const __FlashStringHelper *Name, Module *Parent, Settings::LightsSettings *DefaultSettings);

  /** \brief Logs the current state in JSON format to the serial output
   *  \details Reported fields: status, current brightness, target brightness, timer, ON/OFF time, dimming duration */
  void report() override;
  void refresh_Sec() override; ///< Handles the dimming timeout, the timer and the relay

  /** \brief Sets the brightness of the light
   *  \param NewBrightness 0-100%, other values are limited
   *  \param LogThis       true - log the change
   *  \param StoreSetting  true - save as the new target brightness (also ends the temporary dimming), false - only apply it to the dimming output */
  void setBrightness(int NewBrightness, bool LogThis, bool StoreSetting);

  /** \brief Turns the light on or off
   *  \param NewStatus true - On, false - Off
   *  \param LogThis   true - log the change
   *  \param Silent    true - do not play a sound (default: false) */
  void setLightOnOff(bool NewStatus, bool LogThis, bool Silent = false);

  void dimLightsOnOff();                ///< Temporarily dim the lights while working on the plants
  void setDimDuration(int NewDuration); ///< Length of the temporary dimming in minutes, limited to 1-255

  void setTimerOnOff(bool TimerState);  ///< Enables or disables the timer
  void setOnTime(const char *OnTime);   ///< Format: hhmm (24h), example: 0420. Invalid input is ignored
  void setOnHour(int NewHour);          ///< Limited to 0-23
  void setOnMinute(int NewMinute);      ///< Limited to 0-59
  void setOffTime(const char *OffTime); ///< Format: hhmm (24h), example: 1620. Invalid input is ignored
  void setOffHour(int NewHour);         ///< Limited to 0-23
  void setOffMinute(int NewMinute);     ///< Limited to 0-59

  bool getStatus();                 ///< Returns true if the light is on
  bool getDimmed();                 ///< Returns true if the temporary dimming is active
  int getBrightness();              ///< Returns the target brightness, 0-100%
  char *getBrightnessText();        ///< Target brightness as text (uses ShortMessage)
  char *getCurrentBrightnessText(); ///< Current brightness as text, 0 when the light is off
  char *getTimerOnOffText();        ///< Timer state as text (uses ShortMessage)
  char *getStatusText();            ///< Light status as text (uses ShortMessage)
  char *getStateText();             ///< Light state as text: ON, OFF or DIMMED (uses the label buffer)
  char *getOnTimeText();            ///< Timer ON time as hh:mm text
  char *getOffTimeText();           ///< Timer OFF time as hh:mm text

  uint8_t &OnHour;     ///< Timer: ON hour
  uint8_t &OnMinute;   ///< Timer: ON minute
  uint8_t &OffHour;    ///< Timer: OFF hour
  uint8_t &OffMinute;  ///< Timer: OFF minute
  uint8_t &Brightness; ///< Target light intensity, 0-100%

protected:
  Module *Parent;           ///< The module this component belongs to
  uint8_t &RelayPin;        ///< Pin controlling the AC relay
  uint8_t &DimmingPin;      ///< PWM pin, drives the dimming optocoupler
  uint8_t &DimmingLimit;    ///< Lowest dimming level of the LED driver (%)
  uint8_t &DimmingDuration; ///< Timeout of temporary dimming (minutes)
  bool &Status;             ///< Lights ON or OFF
  bool &TimerEnabled;       ///< true - the timer switches the light on and off

  bool Dimmed = false;       ///< Temporary dimming active
  uint32_t DimmingTimer = 0; ///< When temporary dimming started

  void checkTimer();  ///< Switches the light according to the timer
  void updateRelay(); ///< Sets the relay according to Status and Dimmed

private:
  void playSound(bool On); ///< Plays the on or off sound, if a Sound component is present
};