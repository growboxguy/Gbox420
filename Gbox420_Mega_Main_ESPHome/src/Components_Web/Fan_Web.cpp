/*! \file
 *  \brief     Implementation of the Fan_Web class, documented in Fan_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "Fan_Web.h"

Fan_Web::Fan_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::FanSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), Fan(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this);
}

bool Fan_Web::commandEvent(char *Command, char * /*Data*/)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("O")))
    TurnOff();
  else if (isCmd(PSTR("L")))
    SetLowSpeed();
  else if (isCmd(PSTR("H")))
    SetHighSpeed();
  else
    return false;

  return true;
}