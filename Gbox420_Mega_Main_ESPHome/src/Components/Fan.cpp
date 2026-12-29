/*! \file
 *  \brief     Implementation of the Fan class, documented in Fan.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Fan.h"
#include "Sound.h"

Fan::Fan(const __FlashStringHelper *Name, Module *Parent, Settings::FanSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      State(DefaultSettings->State),
      HighSpeed(DefaultSettings->HighSpeed),
      OnOffPin(DefaultSettings->OnOffPin),
      SpeedPin(DefaultSettings->SpeedPin)
{
  checkFanStatus(); // Set the levels before enabling the outputs, avoids a relay glitch
  pinMode(OnOffPin, OUTPUT);
  if (SpeedPin != 0)
    pinMode(SpeedPin, OUTPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Minute(this);
}

void Fan::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%d\"}}"), (PGM_P)Name, fanSpeed());
  logToSerials(LongMessage, true, 0);
}

void Fan::refresh_Minute()
{
  checkFanStatus();
}

void Fan::checkFanStatus()
{
  digitalWrite(OnOffPin, State ? LOW : HIGH); // LOW activates the relay
  if (SpeedPin != 0)
    digitalWrite(SpeedPin, HighSpeed ? LOW : HIGH);
}

void Fan::setSpeed(bool NewState, bool NewHighSpeed)
{
  State = NewState;
  HighSpeed = NewHighSpeed;
  checkFanStatus();
  logToSerials(getName(F("speed updated")), true, 1);
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(State);
}

void Fan::TurnOff()
{
  setSpeed(false, false);
}

void Fan::SetLowSpeed()
{
  setSpeed(true, false);
}

void Fan::SetHighSpeed()
{
  // A single-speed fan has no speed relay; both L and H turn it on.
  setSpeed(true, SpeedPin != 0);
}

uint8_t Fan::fanSpeed()
{
  if (!State)
    return 0;
  if (SpeedPin == 0)
    return 1;
  return HighSpeed ? 2 : 1;
}

char *Fan::fanSpeedText()
{
  return toText(fanSpeed()); // Uses ShortMessage instead of a private buffer
}