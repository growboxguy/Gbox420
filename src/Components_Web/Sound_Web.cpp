/*! \file
 *  \brief     Implementation of the Sound_Web class, documented in Sound_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "Sound_Web.h"

Sound_Web::Sound_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::SoundSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), Sound(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this); // Parent->SoundFeedback is already set by the Sound constructor
}

void Sound_Web::refresh_Sec()
{
  Sound::refresh_Sec();
  if (PlayEE)
  {
    PlayEE = false;
    EE();
  }
}

bool Sound_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("E")))
  {
    bool HasValue = Data != nullptr && Data[0] != '\0';
    setSoundOnOff(HasValue ? toBool(Data) : !Enabled); // No value: toggle
  }
  else if (isCmd(PSTR("EE")))
    playEE();
  else
    return false;

  return true;
}

// EE Section, can delete everything below if you need to save space

void Sound_Web::playEE()
{
  PlayEE = true;
}

const PROGMEM int Sound_Web::melody[] = {
    // https://www.arduino.cc/reference/en/language/variables/utilities/progmem/
    2637, 2637, 0, 2637,
    0, 2093, 2637, 0,
    3136, 0, 0, 0,
    1568, 0, 0, 0,

    2093, 0, 0, 1568,
    0, 0, 1319, 0,
    0, 1760, 0, 1976,
    0, 1865, 1760, 0,

    1568, 2637, 3136,
    3520, 0, 2794, 3136,
    0, 2637, 0, 2093,
    2349, 1976, 0, 0,

    2093, 0, 0, 1568,
    0, 0, 1319, 0,
    0, 1760, 0, 1976,
    0, 1865, 1760, 0,

    1568, 2637, 3136,
    3520, 0, 2794, 3136,
    0, 2637, 0, 2093,
    2349, 1976, 0, 0,

    0, 0, 0,

    262, 523, 220, 440,
    233, 466, 0,
    0,
    262, 523, 220, 440,
    233, 466, 0,
    0,
    175, 349, 147, 294,
    156, 311, 0,
    0,
    175, 349, 147, 294,
    156, 311, 0,
    0, 311, 277, 294,
    277, 311,
    311, 208,
    196, 277,
    262, 370, 349, 165, 466, 440,
    415, 311, 247,
    233, 220, 208};

const PROGMEM uint8_t Sound_Web::tempo[] = {
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,

    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,

    9, 9, 9,
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,

    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,

    9, 9, 9,
    12, 12, 12, 12,
    12, 12, 12, 12,
    12, 12, 12, 12,

    30, 30, 30,

    12, 12, 12, 12,
    12, 12, 6,
    3,
    12, 12, 12, 12,
    12, 12, 6,
    3,
    12, 12, 12, 12,
    12, 12, 6,
    3,
    12, 12, 12, 12,
    12, 12, 6,
    6, 18, 18, 18,
    6, 6,
    6, 6,
    6, 6,
    18, 18, 18, 18, 18, 18,
    10, 10, 10,
    10, 10, 10};

void Sound_Web::EE()
{
  logToSerials(getName(F("♬Easter egg♬")), true, 1);
  for (uint8_t thisNote = 0; thisNote < sizeof(tempo); thisNote++)
  {
    int noteDuration = 1000 / pgm_read_byte(&tempo[thisNote]); // tempo is stored in PROGMEM (Flash), cannot read from it as RAM array (temp[thisNote] would not work) // https://forum.arduino.cc/index.php?topic=106603.0
    buzz(pgm_read_word(&melody[thisNote]), noteDuration);      // A 0 Hz note is a rest: buzz() returns immediately
    delay(noteDuration);                                       // Pause after the note, or the length of a rest
    wdt_reset();                                               // Reset Watchdog timeout to avoid Arduino reseting while playing the song
  }
}