/*! \file
 *  \brief     Temperature and humidity sensor (DHT11 / DHT22)
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <DHT.h> // DHT11 or DHT22 digital humidity and temperature sensor
#include "420Common.h"
#include "420Module.h"

/**
  \brief Temperature and humidity sensor (DHT11 / DHT22)
  \details Read every five seconds. The temperature unit follows the Metric setting.
*/
class DHTSensor : virtual public Common
{
public:
  /** \brief Constructor: starts the sensor and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (pin and sensor type) */
  DHTSensor(const __FlashStringHelper *Name, Module *Parent, Settings::DHTSensorSettings *DefaultSettings);

  void report() override;          ///< Log the last readings in JSON format
  void refresh_FiveSec() override; ///< Takes a new reading
  void readSensor();               ///< Updates Temp and Humidity

  /** \brief Gets the last temperature reading
   *  \return Temperature in °C if Metric, otherwise °F */
  float getTemp();

  /** \brief Gets the last temperature reading as text
   *  \return Temperature with two decimals and no unit, stored in ShortMessage */
  char *getTempText();

  /** \brief Gets the last humidity reading
   *  \return Relative humidity in % */
  float getHumidity();

  /** \brief Gets the last humidity reading as text
   *  \return Relative humidity with two decimals and no % sign, stored in ShortMessage */
  char *getHumidityText();

protected:
  DHT Sensor;            ///< The DHT library object
  float Temp = 0.0;      ///< Last temperature reading, °C if Metric, otherwise °F
  float Humidity = 0.0;  ///< Last relative humidity reading in %
};