/*! \file
 *  \brief     Implementation of the Switch class, documented in Switch.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "Switch.h"

Switch::Switch(const __FlashStringHelper *Name, uint8_t Pin, bool NegativeLogic, uint16_t FlipDelay)
    : Common(Name),
      Pin(Pin),
      NegativeLogic(NegativeLogic),
      FlipDelay(FlipDelay)
{
  turnOff(); // Set the OFF level before enabling the output, avoids a relay glitch. Calls Switch::turnOff() even in a child class: the child is not constructed yet
  pinMode(Pin, OUTPUT);
}

void Switch::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\"}}"), (PGM_P)Name, getStateText());
  logToSerials(LongMessage, true, 0);
}

void Switch::flip()
{
  if (State)
    turnOff();
  else
    turnOn();
}

void Switch::turnOn()
{
  State = true;
  digitalWrite(Pin, NegativeLogic ? LOW : HIGH);
}

void Switch::turnOn_Wait()
{
  turnOn();
  delay(FlipDelay);
}

void Switch::turnOff()
{
  State = false;
  digitalWrite(Pin, NegativeLogic ? HIGH : LOW);
}

void Switch::turnOff_Wait()
{
  turnOff();
  delay(FlipDelay);
}

bool Switch::getState()
{
  return State;
}

char *Switch::getStateText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_onOff(State);
  }
  else
  {
    return toText(State);
  }
}
