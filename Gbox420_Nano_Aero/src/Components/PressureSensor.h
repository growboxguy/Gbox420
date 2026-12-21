/*! \file
 *  \brief     Analog pressure sensor
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "movingAvg.h"
#include "420Common.h"
#include "420Module.h"

/**
  \brief Analog pressure sensor (0.5 - 4.5V output)
  \details Read every five seconds (and by the Aeroponics logic while it waits for a pressure). Keeps a moving average of the latest readings.
  The pressure is calculated as Ratio * (voltage - Offset), in bar when Metric is set, otherwise in psi.
*/
class PressureSensor : virtual public Common
{
public:
  /** \brief Constructor: starts the moving average, takes a first reading and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (pin and calibration values) */
  PressureSensor(const __FlashStringHelper *Name, Module *Parent, Settings::PressureSensorSettings *DefaultSettings);

  void refresh_FiveSec() override; ///< Takes a new reading
  void report() override;          ///< Log the pressure in JSON format

  /** \brief Takes a reading from the sensor
   *  \param ReturnAverage true (default) - return the moving average, false - return this reading
   *  \return Pressure in bar (Metric) or psi */
  float readPressure(bool ReturnAverage = true);

  /** \brief Latest pressure, without reading the sensor
   *  \param ReturnAverage true (default) - the moving average, false - the latest reading
   *  \return Pressure in bar (Metric) or psi */
  float getPressure(bool ReturnAverage = true);

  /** \brief Latest pressure as text
   *  \param ReturnAverage true (default) - the moving average, false - the latest reading
   *  \param FriendlyFormat true - with a unit (bar / psi), false (default) - number only
   *  \return Pointer to a shared text buffer */
  char *getPressureText(bool ReturnAverage = true, bool FriendlyFormat = false);

protected:
  Module *Parent;               ///< The module this component belongs to
  float Pressure = 0.0;         ///< Latest reading
  movingAvg AveragePressure;    ///< Moving average of the latest readings (stored as pressure * 100)
  const uint8_t &Pin;           ///< Reference to the stored analog pin of the sensor
  float &Offset;                ///< Reference to the stored calibration value: voltage reading at 0 pressure
  float &Ratio;                 ///< Reference to the stored calibration value: voltage to pressure ratio

  /** \brief Logs the current voltage for Offset calibration
   *  \details Should only be called when there is zero pressure. */
  void readOffset();

  /** \brief Sets the calibration Offset and clears the moving average
   *  \param Value Voltage reading at zero pressure */
  void setOffset(float Value);

  /** \brief Sets the calibration Ratio and clears the moving average
   *  \param Value Pressure sensor voltage-to-pressure ratio */
  void setRatio(float Value);
};
