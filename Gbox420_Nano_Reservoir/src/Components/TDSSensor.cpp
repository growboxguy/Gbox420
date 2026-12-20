/*! \file
 *  \brief     Implementation of the TDSSensor class, documented in TDSSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "TDSSensor.h"

TDSSensor::TDSSensor(const __FlashStringHelper *Name, Module *Parent, Settings::TDSSensorSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      Pin(DefaultSettings->Pin),
      PowerPin(DefaultSettings->PowerPin)
{
  digitalWrite(PowerPin, LOW); // The sensor is only powered while taking a reading: set the level before enabling the output
  pinMode(PowerPin, OUTPUT);
  pinMode(Pin, INPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Minute(this);
  logToSerials(F("TDSSensor ready"), true, 3);
}

TDSSensor::TDSSensor(const __FlashStringHelper *Name, Module *Parent, Settings::TDSSensorSettings *DefaultSettings, WaterTempSensor *WaterTempSensor1) : TDSSensor(Name, Parent, DefaultSettings)
{ // constructor with an extra WaterTemperature object
  this->WaterTempSensor1 = WaterTempSensor1;
}

void TDSSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"T\":\"%s\"}}"), (PGM_P)Name, getTDSText());
  logToSerials(LongMessage, true, 0);
}

void TDSSensor::refresh_Minute()
{
  updateTDS(false);
}

void TDSSensor::updateTDS(bool ShowRaw)
{
  digitalWrite(PowerPin, HIGH); // Turn on power
  delay(50);
  int TDSRaw = analogRead(Pin);
  digitalWrite(PowerPin, LOW); // Turn off power
  if (ShowRaw)
  {
    snprintf_P(LongMessage, LongMessageLength, PSTR("%S TDS reading: %d"), (PGM_P)Name, TDSRaw);
    logToSerials(LongMessage, true, 1);
  }

  float Voltage = ((float)TDSRaw) * 5 / 1024;
  if (WaterTempSensor1 && !isnan(WaterTempSensor1->getTemp())) // if a valid Water Temperature is available
  {
    if (Metric)
    {
      Voltage = Voltage / (1.0 + 0.02 * (WaterTempSensor1->getTemp() - 25.0)); // Compensate TDS reading with temperature
    }
    else
    {
      Voltage = Voltage / (1.0 + 0.02 * ((WaterTempSensor1->getTemp() - 32) * 0.55555 - 25.0)); // Compensate TDS reading with temperature
    }
  }
  // The result is rounded to 2 decimals as a long: an int is only 16 bit on the Arduino and overflowed above about 327 ppm
  float Scaled = (133.42 * Voltage * Voltage * Voltage - 255.86 * Voltage * Voltage + 857.39 * Voltage) * 50;
  TDS = (long)(Scaled + 0.5) / 100.0;
  if (TDS > 9999.99)
    TDS = 9999.99; // Maximum limit for positive values
  else if (TDS < -9999.99)
    TDS = -9999.99; // Maximum limit for negative values
}

float TDSSensor::getTDS()
{
  return TDS;
}

char *TDSSensor::getTDSText(bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_TDS(getTDS());
  else
    return toText(getTDS());
}
