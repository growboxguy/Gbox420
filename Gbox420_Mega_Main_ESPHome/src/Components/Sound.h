#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Sound feedback using a piezo buzzer
  \details Sounds are queued with a flag and played at the next one second refresh.
*/
class Sound : virtual public Common
{
public:
  Sound(const __FlashStringHelper *Name, Module *Parent, Settings::SoundSettings *DefaultSettings);

  void report() override;
  void refresh_Sec() override;
  void checkEvents(); ///< Plays the queued sounds
  void playOnSound();
  void playOffSound();
  void playOnOffSound(bool State);
  void setSoundOnOff(bool State);
  bool getEnabledState();
  char *getEnabledStateText();

protected:
  uint8_t &Pin;            ///< Piezo positive (+) pin, through a 330Ω resistor
  bool &Enabled;           ///< Sound ON or OFF
  bool PlayOnSound = true; ///< Queued sounds, true at startup to play both
  bool PlayOffSound = true;

  void OnSound();                                 ///< Rising two tone beep
  void OffSound();                                ///< Falling two tone beep
  void buzz(uint32_t Frequency, uint32_t Length); ///< Hz, milliseconds. Blocking
};