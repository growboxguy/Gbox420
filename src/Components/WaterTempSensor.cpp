/*! \file
 *  \brief     Implementation of the WaterTempSensor class, documented in WaterTempSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "WaterTempSensor.h"

WaterTempSensor::WaterTempSensor(const __FlashStringHelper *Name, Module *Parent, Settings::WaterTempSensorSettings *DefaultSettings)
    : Common(Name),
      TempSensorWire(DefaultSettings->Pin), // Reservoir waterproof temperature sensor (DS18B20). Member objects instead of new: no heap allocation on the small Nano memory
      TempSensor(&TempSensorWire),
      Parent(Parent)
{
  TempSensor.begin();
  TempSensor.requestTemperatures(); // The first conversion waits for the result (up to 750 ms), only done once at startup
  updateTemp();
  TempSensor.setWaitForConversion(false); // From now on requestTemperatures() returns immediately, the result is read at the next refresh
  TempSensor.requestTemperatures();
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("WaterTempSensor ready"), true, 3);
}

void WaterTempSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"T\":\"%s\"}}"), (PGM_P)Name, getTempText());
  logToSerials(LongMessage, true, 0);
}

void WaterTempSensor::refresh_FiveSec()
{
  readSensor();
}

void WaterTempSensor::readSensor()
{
  updateTemp();                     // Result of the conversion started at the previous reading
  TempSensor.requestTemperatures(); // Start the next conversion, does not wait for it
}

void WaterTempSensor::updateTemp()
{
  float TempC = TempSensor.getTempCByIndex(0);
  if (TempC == DEVICE_DISCONNECTED_C) // The library reports a missing sensor as -127 °C, which would be taken as a real reading
  {
    Temp = NAN;
  }
  else
  {
    Temp = Metric ? TempC : DallasTemperature::toFahrenheit(TempC);
  }
}

float WaterTempSensor::getTemp()
{
  return Temp;
}

char *WaterTempSensor::getTempText(bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_temp(Temp);
  else
    return toText(Temp);
}
