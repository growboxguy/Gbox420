#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/AirPump.h"

///< AirPump controller - remote commands from ESPHome

class AirPump_Web : public Common_Web, public AirPump
{
public:
  AirPump_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::AirPumpSettings *DefaultSettings);
  bool commandEvent(char *Command, char *Data) override;
};