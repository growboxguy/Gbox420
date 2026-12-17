#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/Fan.h"

///< Fan controller (2 speed) - remote commands from ESPHome
///< Commands: O (off), L (low speed), H (high speed)

class Fan_Web : public Common_Web, public Fan
{
public:
  Fan_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::FanSettings *DefaultSettings);
  bool commandEvent(char *Command, char *Data) override;
};