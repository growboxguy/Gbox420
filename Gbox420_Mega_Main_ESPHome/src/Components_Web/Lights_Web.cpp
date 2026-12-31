/*! \file
 *  \brief     Implementation of the Lights_Web class, documented in Lights_Web.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Lights_Web.h"

Lights_Web::Lights_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::LightsSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), Lights(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this);
}

bool Lights_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  // On/off
  if (isCmd(PSTR("On")))
    setLightOnOff(true, true);
  else if (isCmd(PSTR("Of")))
    setLightOnOff(false, true);
  else if (isCmd(PSTR("S")))
    setLightOnOff(toBool(Data), true);
  // Timer
  else if (isCmd(PSTR("TOn")))
    setTimerOnOff(true);
  else if (isCmd(PSTR("TOf")))
    setTimerOnOff(false);
  else if (isCmd(PSTR("T")))
    setTimerOnOff(toBool(Data));
  else if (isCmd(PSTR("OnH")))
    setOnHour(toInt(Data));
  else if (isCmd(PSTR("OnM")))
    setOnMinute(toInt(Data));
  else if (isCmd(PSTR("OnT")))
    setOnTime(Data);
  else if (isCmd(PSTR("OfH")))
    setOffHour(toInt(Data));
  else if (isCmd(PSTR("OfM")))
    setOffMinute(toInt(Data));
  else if (isCmd(PSTR("OfT")))
    setOffTime(Data);
  // Dimming
  else if (isCmd(PSTR("D")))
    dimLightsOnOff();
  else if (isCmd(PSTR("B")))
    setBrightness(toInt(Data), true, true);
  else if (isCmd(PSTR("DD")))
    setDimDuration(toInt(Data));
  else if (isCmd(PSTR("DL")))
    setDimLevel(toInt(Data));
  else
    return false;

  return true;
}