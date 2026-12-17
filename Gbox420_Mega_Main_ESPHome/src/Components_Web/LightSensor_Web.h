#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/LightSensor.h"

///< LM393 Light sensor - remote commands from ESPHome
///< Commands: C (calibrate)

class LightSensor_Web : public Common_Web, public LightSensor
{
public:
  LightSensor_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::LightSensorSettings *DefaultSettings, Lights *LightSource);
  bool commandEvent(char *Command, char *Data) override;
};