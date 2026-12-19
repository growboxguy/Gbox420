/*! \file
 *  \brief     Implementation of the AirPump class, documented in AirPump.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "AirPump.h"
#include "Sound.h"

AirPump::AirPump(const __FlashStringHelper *Name, Module *Parent, Settings::AirPumpSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      State(DefaultSettings->State),
      Pin(DefaultSettings->Pin)
{
  checkStatus(); // Set the level before enabling the output, avoids a relay glitch
  pinMode(Pin, OUTPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Minute(this);
}

void AirPump::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\"}}"), (PGM_P)Name, getStateText());
  logToSerials(LongMessage, true, 0);
}

void AirPump::refresh_Minute()
{
  checkStatus();
}

void AirPump::checkStatus()
{
  digitalWrite(Pin, State ? LOW : HIGH); // LOW activates the relay
}

void AirPump::TurnOn()
{
  setState(true);
}

void AirPump::TurnOff()
{
  setState(false);
}

void AirPump::setState(bool NewState)
{
  State = NewState;
  checkStatus();
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(State);
  logToSerials(getName(toText_onOff(State)), true, 1);
}

bool AirPump::getState()
{
  return State;
}

char *AirPump::getStateText()
{
  return toText(State);
}