/*! \file
 *  \brief     Implementation of the WeightSensor class, documented in WeightSensor.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "WeightSensor.h"

WeightSensor::WeightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::WeightSensorSettings *DefaultSettings)
    : Common(Name),
      Scale(DefaultSettings->Scale),
      Offset(DefaultSettings->Offset),
      Parent(Parent)
{
  Sensor.begin(DefaultSettings->DTPin, DefaultSettings->SCKPin);
  Sensor.set_scale(Scale);
  Sensor.set_offset(Offset);
  Parent->addToReportQueue(this);
  readWeight();
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("WeightSensor ready"), true, 3);
}

void WeightSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"W\":\"%s\"}}"), (PGM_P)Name, getWeightText());
  logToSerials(LongMessage, true, 0);
}

void WeightSensor::refresh_FiveSec()
{
  if (TareRequested)
  {
    tare();
  }
  if (CalibrateRequested)
  {
    CalibrateRequested = false;
    calibrate();
  }
  readWeight();
}

float WeightSensor::readWeight()
{
  if (Sensor.wait_ready_timeout(500))
  {
    float NewWeight = Sensor.get_units(); // constrain() is a macro that evaluates its first argument several times: read the sensor only once
    Weight = constrain(NewWeight, -999.99f, 999.99f);
  }
  return Weight;
}

float WeightSensor::getWeight()
{
  return Weight;
}

char *WeightSensor::getWeightText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(getWeight());
  }
  else
  {
    return toText(getWeight());
  }
}

void WeightSensor::tareRequest()
{
  TareRequested = true;
  playSound(true);
}

void WeightSensor::tare()
{
  TareRequested = false;                // Clear the flag requesting a tare
  if (!Sensor.wait_ready_timeout(1000)) // tare() would wait forever for a missing HX711 and the watchdog would reset the Arduino
  {
    logToSerials(getName(F("tare timeout")), true, 1);
    return;
  }
  Sensor.tare();
  Offset = Sensor.get_offset();
  snprintf_P(LongMessage, LongMessageLength, PSTR("%S offset %ld"), (PGM_P)Name, Offset);
  logToSerials(LongMessage, true, 1);
}

void WeightSensor::triggerCalibration(float NewKnownWeight)
{
  KnownWeight = NewKnownWeight;
  CalibrateRequested = true;
  playSound(true);
}

void WeightSensor::calibrate()
{
  if (KnownWeight <= 0.0f) // Would divide by zero
  {
    logToSerials(getName(F("calibration needs a known weight above 0")), true, 1);
    return;
  }
  if (!Sensor.wait_ready_timeout(1000))
  {
    logToSerials(getName(F("calibration timeout")), true, 1);
    return;
  }
  Scale = Sensor.get_value(10) / KnownWeight; // Average of 10 readings, a single reading is too noisy for a calibration
  Sensor.set_scale(Scale);
  strlcpy(LongMessage, getName(F("scale ")), LongMessageLength); // getName() writes ShortMessage, toText() below overwrites it: the name is copied first
  strlcat(LongMessage, toText(Scale), LongMessageLength);
  logToSerials(LongMessage, true, 1);
}

void WeightSensor::setScale(float NewScale)
{
  Scale = NewScale;
  Sensor.set_scale(Scale);
}

void WeightSensor::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}
