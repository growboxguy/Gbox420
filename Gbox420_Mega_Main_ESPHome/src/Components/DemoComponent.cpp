/*! \file
 *  \brief     Implementation of the DemoComponent class, documented in DemoComponent.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#include "DemoComponent.h"
#include "Sound.h"

DemoComponent::DemoComponent(const __FlashStringHelper *Name, Module *Parent, Settings::DemoComponentSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent)
{
  StartTime = millis();
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);

  if (Debug)
  {
    logToSerials(getName(F("initialized")), true, 1);
  }
}

void DemoComponent::report()
{
  // Report all demo values in JSON format
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"B\":\"%d\",\"I\":\"%d\",\"F\":\"%s\",\"T\":\"%s\",\"U\":\"%lu\"}}"),
             (PGM_P)Name,
             BoolValue,
             IntValue,
             toText(FloatValue),
             toText(getCpuTemperature()),
             getUptime());
  logToSerials(LongMessage, true, 0);
}

void DemoComponent::refresh_Sec()
{
  // Called every second - could update simulated values
  if (Debug)
  {
    logToSerials(getName(F("tick")), true, 2);
  }
}

void DemoComponent::refresh_FiveSec()
{
  // Called every five seconds - could update simulated values
  if (Debug)
  {
    logToSerials(getName(F("5s refresh")), true, 2);
  }
}

void DemoComponent::setBoolValue(bool Value)
{
  BoolValue = Value;
  logToSerials(getName(F("bool set")), true, 1);
  playSound(Value);
}

void DemoComponent::setIntValue(int Value)
{
  IntValue = Value;
  logToSerials(getName(F("int set")), true, 1);
  playSound(true);
}

void DemoComponent::setFloatValue(float Value)
{
  FloatValue = Value;
  logToSerials(getName(F("float set")), true, 1);
  playSound(true);
}

void DemoComponent::playTestSound()
{
  if (Parent->SoundFeedback)
  {
    Parent->SoundFeedback->playOnSound();
    delay(200);
    Parent->SoundFeedback->playOffSound();
  }
  logToSerials(getName(F("test sound")), true, 1);
}

bool DemoComponent::getBoolValue()
{
  return BoolValue;
}

int DemoComponent::getIntValue()
{
  return IntValue;
}

float DemoComponent::getFloatValue()
{
  return FloatValue;
}

char *DemoComponent::getBoolValueText()
{
  return toText(BoolValue ? 1 : 0);
}

char *DemoComponent::getIntValueText()
{
  return toText(IntValue);
}

char *DemoComponent::getFloatValueText()
{
  return toText(FloatValue);
}

float DemoComponent::getCpuTemperature()
{
  // Simulated CPU temperature - in a real implementation this would read from a sensor
  // For demo purposes, we simulate a temperature that varies slightly
  static float BaseTemp = 25.0f;
  static unsigned long LastUpdate = 0;
  unsigned long Now = millis();

  if (Now - LastUpdate > 5000) // Update every 5 seconds
  {
    LastUpdate = Now;
    // Simulate temperature variation between 24-28°C
    BaseTemp = 25.0f + (random(-10, 10) / 10.0f);
  }

  return BaseTemp;
}

unsigned long DemoComponent::getUptime()
{
  return (millis() - StartTime) / 1000;
}

void DemoComponent::playSound(bool State)
{
  if (Parent->SoundFeedback)
  {
    Parent->SoundFeedback->playOnOffSound(State);
  }
}
