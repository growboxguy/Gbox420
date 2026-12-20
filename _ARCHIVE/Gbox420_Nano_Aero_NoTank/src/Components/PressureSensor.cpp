/*! \file
 *  \brief     Implementation of the PressureSensor class, documented in PressureSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "PressureSensor.h"

PressureSensor::PressureSensor(const __FlashStringHelper *Name, Module *Parent, Settings::PressureSensorSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      AveragePressure(MovingAverageDepth), // Member object instead of new: no heap allocation on the small Nano memory
      Pin(DefaultSettings->Pin),
      Offset(DefaultSettings->Offset),
      Ratio(DefaultSettings->Ratio)
{
  AveragePressure.begin();
  readPressure(false); // First reading: the average is never empty
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("PressureSensor ready"), true, 3);
}

void PressureSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"P\":\"%s\"}}"), (PGM_P)Name, getPressureText(false));
  logToSerials(LongMessage, true, 0);
}

void PressureSensor::refresh_FiveSec()
{
  readPressure();
}

float PressureSensor::readPressure(bool ReturnAverage)
{
  float Voltage = ((float)analogRead(Pin)) * 5 / 1024;
  if (Metric)
    Pressure = Ratio * (Voltage - Offset) * 1.0f; // unit: bar / 100kPa
  else
    Pressure = Ratio * (Voltage - Offset) * 14.5038f; // unit: PSI
  AveragePressure.reading(Pressure * 100);
  if (ReturnAverage)
  {
    return AveragePressure.getAvg() / 100.0;
  }
  else
  {
    return Pressure;
  }
}

float PressureSensor::getPressure(bool ReturnAverage)
{
  if (ReturnAverage)
    return AveragePressure.getAvg() / 100.0;
  else
    return Pressure;
}

char *PressureSensor::getPressureText(bool ReturnAverage, bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_pressure(getPressure(ReturnAverage));
  else
    return toText(getPressure(ReturnAverage));
}

void PressureSensor::readOffset()
{ // Should only be called when there is 0 pressure
  float sum = 0;
  for (uint8_t i = 0; i < 50; i++)
  {
    sum += analogRead(Pin);
    delay(10);
    wdt_reset();
  }
  float AeroOffsetRecommendation = (sum / 50) * 5 / 1024; // Reads voltage at 0 pressure
  snprintf_P(LongMessage, LongMessageLength, PSTR("%S Offset: %s"), (PGM_P)Name, toText(AeroOffsetRecommendation));
  logToSerials(LongMessage, true, 1);
}

void PressureSensor::setOffset(float Value)
{
  Offset = Value;
  AveragePressure.reset();
  logToSerials(getName(F("offset updated")), true, 1);
}

void PressureSensor::setRatio(float Value)
{
  Ratio = Value;
  AveragePressure.reset();
  logToSerials(getName(F("ratio updated")), true, 1);
}
