/*! \file
 *  \brief     Implementation of the AirPump_Web class, documented in AirPump_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "AirPump_Web.h"

AirPump_Web::AirPump_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::AirPumpSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), AirPump(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this);
}

bool AirPump_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("On")))
    TurnOn();
  else if (isCmd(PSTR("Of")))
    TurnOff();
  else if (isCmd(PSTR("S")))
    setState(toBool(Data));
  else
    return false;

  return true;
}