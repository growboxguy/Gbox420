#pragma once

#include <DHT.h> ///< DHT11 or DHT22 digital humidity and temperature sensor
#include "420Common.h"
#include "420Module.h"

/**
  \brief Temperature and humidity sensor (DHT11 / DHT22)
  \details Read every five seconds. The temperature unit follows the Metric setting.
*/
class DHTSensor : virtual public Common
{
public:
  DHTSensor(const __FlashStringHelper *Name, Module *Parent, Settings::DHTSensorSettings *DefaultSettings);

  void report() override;          ///< Log the last readings in JSON format
  void refresh_FiveSec() override; ///< Takes a new reading
  void readSensor();               ///< Updates Temp and Humidity
  float getTemp();                 ///< Celsius if Metric, otherwise Fahrenheit
  char *getTempText();
  float getHumidity(); ///< Relative humidity in %
  char *getHumidityText();

protected:
  DHT Sensor;
  float Temp = 0.0;
  float Humidity = 0.0;
};