/*! \file
 *  \brief     Implementation of the Sound class, documented in Sound.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Sound.h"

Sound::Sound(const __FlashStringHelper *Name, Module *Parent, Settings::SoundSettings *DefaultSettings)
    : Common(Name),
      Pin(DefaultSettings->Pin),
      Enabled(DefaultSettings->Enabled)
{
  Parent->SoundFeedback = this; // Other components use this for sound feedback
  pinMode(Pin, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToReportQueue(this);
  checkEvents();
}

void Sound::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%d\"}}"), (PGM_P)Name, getEnabledState());
  logToSerials(LongMessage, true, 0);
}

void Sound::refresh_Sec()
{
  checkEvents();
}

void Sound::checkEvents()
{
  if (Enabled)
  {
    if (PlayOffSound)
      OffSound();
    if (PlayOnSound)
      OnSound();
  }
  PlayOnSound = false;
  PlayOffSound = false;
}

void Sound::playOnSound() { PlayOnSound = true; }
void Sound::playOffSound() { PlayOffSound = true; }

void Sound::playOnOffSound(bool State)
{
  if (State)
    playOnSound();
  else
    playOffSound();
}

void Sound::setSoundOnOff(bool State)
{
  Enabled = State;
  playOnOffSound(Enabled);
  logToSerials(getName(toText_enabledDisabled(Enabled)), true, 1);
}

void Sound::OnSound()
{
  buzz(250, 100);
  delay(20);
  buzz(750, 100);
}

void Sound::OffSound()
{
  buzz(750, 100);
  delay(20);
  buzz(250, 100);
}

void Sound::buzz(uint32_t Frequency, uint32_t Length)
{
  if (Frequency == 0 || Length == 0)
    return;

  digitalWrite(LED_BUILTIN, HIGH);
  uint32_t HalfPeriod = 1000000 / Frequency / 2; // microseconds
  HalfPeriod = constrain(HalfPeriod, 1, 16000);  // delayMicroseconds() max is ~16383; clamp to avoid a tight loop at high frequencies
  uint32_t Cycles = (uint32_t)(((uint64_t)Frequency * Length) / 1000); // uint64_t prevents overflow on Frequency * Length
  for (uint32_t i = 0; i < Cycles; i++)
  {
    digitalWrite(Pin, HIGH);
    delayMicroseconds(HalfPeriod);
    digitalWrite(Pin, LOW);
    delayMicroseconds(HalfPeriod);
  }
  digitalWrite(LED_BUILTIN, LOW);
}

bool Sound::getEnabledState() { return Enabled; }
char *Sound::getEnabledStateText() { return toText(Enabled); }