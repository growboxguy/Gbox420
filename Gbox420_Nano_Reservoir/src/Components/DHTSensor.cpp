/*! \file
 *  \brief     Implementation of the DHTSensor class, documented in DHTSensor.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */
 
#include "DHTSensor.h"
 
DHTSensor::DHTSensor(const __FlashStringHelper *Name, Module *Parent, Settings::DHTSensorSettings *DefaultSettings)
    : Common(Name),
      Sensor(DefaultSettings->Pin, DefaultSettings->Type)
{
  Sensor.begin();
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
}
 
void DHTSensor::report()
{
  // toText() always returns ShortMessage: calling it twice inside one snprintf() would print the last value twice.
  // Each value is converted and copied into LongMessage before the next conversion.
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"T\":\"%s\""), (PGM_P)Name, toText(Temp));
  appendField(F("H"), toText(Humidity));
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}
 
void DHTSensor::refresh_FiveSec()
{
  readSensor();
}
 
void DHTSensor::readSensor()
{
  Temp = Sensor.readTemperature(!Metric); // true returns Fahrenheit
  Humidity = Sensor.readHumidity();
}
 
float DHTSensor::getTemp()
{
  return Temp;
}
 
char *DHTSensor::getTempText()
{
  return toText(Temp);
}
 
float DHTSensor::getHumidity()
{
  return Humidity;
}
 
char *DHTSensor::getHumidityText()
{
  return toText(Humidity);
}
 