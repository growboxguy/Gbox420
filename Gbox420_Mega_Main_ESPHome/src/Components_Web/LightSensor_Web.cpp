#include "LightSensor_Web.h"

LightSensor_Web::LightSensor_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::LightSensorSettings *DefaultSettings, Lights *LightSource)
    : Common(Name), Common_Web(Name), LightSensor(Name, Parent, DefaultSettings, LightSource)
{
  Parent->addToCommandQueue(this);
}

bool LightSensor_Web::commandEvent(char *Command, char * /*Data*/)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("C")))
    triggerCalibration();
  else
    return false;

  return true;
}