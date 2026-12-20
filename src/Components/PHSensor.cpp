/*! \file
 *  \brief     Implementation of the PHSensor class, documented in PHSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "PHSensor.h"

static const uint8_t PHSamples = 10; ///< Number of analog readings averaged into one pH reading. 10 x 1023 still fits into a uint16_t

PHSensor::PHSensor(const __FlashStringHelper *Name, Module *Parent, Settings::PHSensorSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      Pin(DefaultSettings->Pin),             // Reference to the stored setting
      Intercept(DefaultSettings->Intercept), // Reference to the stored setting
      Slope(DefaultSettings->Slope)          // Reference to the stored setting
{
  pinMode(Pin, INPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("PHSensor ready"), true, 3);
}

void PHSensor::refresh_FiveSec()
{
  updatePH(false);
}

void PHSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"P\":\"%s\"}}"), (PGM_P)Name, getPHText());
  logToSerials(LongMessage, true, 0);
}

void PHSensor::updatePH(bool ShowRaw)
{
  analogRead(Pin); // The first reading after the multiplexer switched to this pin can be off: discard it
  uint16_t Sum = 0;
  for (uint8_t i = 0; i < PHSamples; i++)
  {
    Sum += analogRead(Pin);
  }
  float PHRaw = Sum / (float)PHSamples;
  if (ShowRaw)
  {
    snprintf_P(LongMessage, LongMessageLength, PSTR("%S analog read: %s"), (PGM_P)Name, toText(PHRaw));
    logToSerials(LongMessage, true, 1);
  }
  PH = Slope * PHRaw + Intercept;
  if (PH > 9.99)
    PH = 9.99; // Maximum limit for positive values
  else if (PH < -9.99)
    PH = -9.99; // Maximum limit for negative values
}

float PHSensor::getPH(bool /*ReturnAverage*/)
{
  return PH;
}

char *PHSensor::getPHText(bool ReturnAverage)
{
  return toText(getPH(ReturnAverage));
}

void PHSensor::setSlope(float Value)
{
  Slope = Value;
  logToSerials(getName(F("slope updated")), true, 1);
}

void PHSensor::setIntercept(float Value)
{
  Intercept = Value;
  logToSerials(getName(F("intercept updated")), true, 1);
}
