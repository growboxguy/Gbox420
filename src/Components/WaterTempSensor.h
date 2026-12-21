/*! \file
 *  \brief     Waterproof temperature sensor (DS18B20)
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <OneWire.h>           // DS18B20 waterproof temperature sensor
#include <DallasTemperature.h> // DS18B20 waterproof temperature sensor
#include "420Common.h"
#include "420Module.h"

/**
  \brief Waterproof temperature sensor (DS18B20) measuring the temperature of the nutrient solution
  \details Read every five seconds. The conversion of a DS18B20 takes up to 750 ms, so the sensor does not wait for it:
  every refresh reads the result of the conversion started at the previous refresh, then starts the next one.
  The temperature unit follows the Metric setting. A disconnected sensor is reported as NaN (shown as -1.00 in texts).
*/
class WaterTempSensor : virtual public Common
{
public:
  /** \brief Constructor: starts the sensor, takes the first reading and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (data pin) */
  WaterTempSensor(const __FlashStringHelper *Name, Module *Parent, Settings::WaterTempSensorSettings *DefaultSettings);

  void refresh_FiveSec() override; ///< Reads the previous conversion and starts the next one
  void report() override;          ///< Log the temperature in JSON format
  void readSensor();               ///< Reads the result of the previous conversion into Temp and starts the next conversion
  float getTemp();                 ///< Celsius if Metric, otherwise Fahrenheit. NaN if the sensor is not connected

  /** \brief Temperature as text
   *  \param FriendlyFormat true - with a unit (C / F), false (default) - number only
   *  \return Pointer to ShortMessage containing the temperature with two decimals */
  char *getTempText(bool FriendlyFormat = false);

  float Temp = 0.0; ///< Latest reading, °C if Metric, otherwise °F. NaN if the sensor is not connected

private:
  OneWire TempSensorWire;          ///< The 1-Wire bus of the sensor
  DallasTemperature TempSensor;    ///< The DS18B20 library object
  void updateTemp();               ///< Reads the latest finished conversion into Temp

protected:
  Module *Parent; ///< The module this component belongs to
};
