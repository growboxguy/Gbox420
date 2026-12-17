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
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"T\":\"%s\",\"H\":\"%s\"}}"), (PGM_P)Name, toText(Temp), toText(Humidity));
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
