#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/Sound.h"

///< Sound feedback buzzer - remote commands from ESPHome
///< Commands: E <0/1> (sound on/off, no value toggles), EE (easter egg)

class Sound_Web : public Common_Web, public Sound
{
public:
  Sound_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::SoundSettings *DefaultSettings);
  bool commandEvent(char *Command, char *Data) override;
  void refresh_Sec() override;
  void playEE();

private:
  void EE();
  bool PlayEE = false;
  static const int melody[] PROGMEM;
  static const uint8_t tempo[] PROGMEM;
};
