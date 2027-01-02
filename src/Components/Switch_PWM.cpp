/*! \file
 *  \brief     Implementation of the Switch_PWM class, documented in Switch_PWM.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Switch_PWM.h"

Switch_PWM::Switch_PWM(const __FlashStringHelper *Name, uint8_t &Pin, uint8_t &DutyCycle, uint8_t &DutyCycleLowLimit, uint8_t &DutyCycleHighLimit, bool &NegativeLogic)
    : Switch(Name, Pin, NegativeLogic, 0),
      NegativeLogic(NegativeLogic),
      Pin(Pin),
      DutyCycle(DutyCycle),
      DutyCycleLowLimit(DutyCycleLowLimit),
      DutyCycleHighLimit(DutyCycleHighLimit)
{
  turnOff(); // Set the OFF level before enabling the output
  pinMode(Pin, OUTPUT);
}

void Switch_PWM::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"DC\":\"%s\"}}"), (PGM_P)Name, getDutyCycleText());
  logToSerials(LongMessage, true, 0);
}

void Switch_PWM::setDutyCycle(uint8_t NewDutyCycle)
{
  if (NewDutyCycle > 100)
    NewDutyCycle = 100;
  if (DutyCycle == NewDutyCycle)
    return;
  DutyCycle = NewDutyCycle;
  if (State) // Already on: apply the new duty cycle right away
    turnOn();
}

void Switch_PWM::turnOn()
{
  State = true;
  // Clamp all settings to 0-100% to protect against invalid EEPROM values
  uint8_t LowLimit = min(DutyCycleLowLimit, (uint8_t)100);
  uint8_t HighLimit = min(DutyCycleHighLimit, (uint8_t)100);
  uint8_t Duty = min(DutyCycle, (uint8_t)100);
  int Low = int(255 * (LowLimit / 100.0f));
  int High = int(255 * (HighLimit / 100.0f));
  int Mapped = constrain(map(Duty, 0, 100, Low, High), 0, 255); // map() does not clamp the output
  analogWrite(Pin, NegativeLogic ? 255 - Mapped : Mapped);
}

void Switch_PWM::turnOff()
{
  State = false;
  digitalWrite(Pin, NegativeLogic ? HIGH : LOW); // digitalWrite also stops the PWM signal on the pin
}

uint8_t Switch_PWM::getDutyCycle()
{
  return DutyCycle;
}

char *Switch_PWM::getDutyCycleText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_percentage(DutyCycle);
  }
  else
  {
    return toText(DutyCycle);
  }
}
