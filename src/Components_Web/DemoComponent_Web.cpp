/*! \file
 *  \brief     Implementation of the DemoComponent_Web class, documented in DemoComponent_Web.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#include "DemoComponent_Web.h"

DemoComponent_Web::DemoComponent_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::DemoComponentSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), DemoComponent(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this);
}

bool DemoComponent_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  bool HasValue = Data != nullptr && Data[0] != '\0';

  if (isCmd(PSTR("B")))
  {
    // Boolean: no value toggles, otherwise parse the value
    setBoolValue(HasValue ? toBool(Data) : !getBoolValue());
  }
  else if (isCmd(PSTR("I")))
  {
    // Integer value
    if (HasValue)
      setIntValue(toInt(Data));
    else
      return false;
  }
  else if (isCmd(PSTR("F")))
  {
    // Float value
    if (HasValue)
      setFloatValue(toFloat(Data));
    else
      return false;
  }
  else if (isCmd(PSTR("S")))
  {
    // Play test sound
    playTestSound();
  }
  else if (isCmd(PSTR("R")))
  {
    // Report current state
    report();
  }
  else
  {
    return false;
  }

  return true;
}
