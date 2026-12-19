/*! \file
 *  \brief     Implementation of the LightSensor class, documented in LightSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "LightSensor.h"

LightSensor::LightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::LightSensorSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      DigitalPin(DefaultSettings->DigitalPin),
      AnalogPin(DefaultSettings->AnalogPin)
{
  pinMode(DigitalPin, INPUT);
  pinMode(AnalogPin, INPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
}

void LightSensor::refresh_FiveSec()
{
  Dark = digitalRead(DigitalPin);
  LightReading = readLight();
}

void LightSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"R\":\"%d\",\"D\":\"%d\"}}"), (PGM_P)Name, LightReading, Dark);
  logToSerials(LongMessage, true, 0);
}

// Readings

int LightSensor::readLight() { return 1023 - analogRead(AnalogPin); }
int LightSensor::getReading() { return LightReading; }
bool LightSensor::getDark() { return Dark; }
char *LightSensor::getDarkText(bool UseWords) { return UseWords ? toText_yesNo(Dark) : toText(Dark); }
char *LightSensor::getReadingText() { return toText(LightReading); }