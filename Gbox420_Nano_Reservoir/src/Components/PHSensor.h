/*! \file
 *  \brief     pH sensor with an analog output
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Analog pH sensor
  \details Read every five seconds as the average of 10 analog readings. The pH is calculated as Slope * reading + Intercept.
  The calibration values (Slope, Intercept) are references to the stored settings.
*/
class PHSensor : virtual public Common
{
public:
  /** \brief Constructor: sets the input pin and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (pin and calibration values) */
  PHSensor(const __FlashStringHelper *Name, Module *Parent, Settings::PHSensorSettings *DefaultSettings);

  void refresh_FiveSec() override; ///< Takes a new reading
  void report() override;          ///< Log the pH in JSON format

  /** \brief Latest pH
   *  \param ReturnAverage Not used, kept for compatibility. The reading is always an average of 10 analog readings
   *  \return pH limited to -9.99 .. 9.99 */
  float getPH(bool ReturnAverage = true);

  /** \brief Latest pH as text
   *  \param ReturnAverage Not used, kept for compatibility
   *  \return Pointer to ShortMessage containing the pH with two decimals and no unit */
  char *getPHText(bool ReturnAverage = true);

protected:
  Module *Parent;   ///< The module this component belongs to
  uint8_t &Pin;     ///< Reference to the stored analog pin of the sensor (Po)
  float PH = 0.0;   ///< Latest pH
  float &Intercept; ///< Reference to the stored calibration value: pH at an analog reading of 0
  float &Slope;     ///< Reference to the stored calibration value: change of the pH per analog reading step

  /** \brief Takes a reading and calculates the pH
   *  \param ShowRaw true - also log the raw analog reading (used for the calibration) */
  void updatePH(bool ShowRaw);

  void setSlope(float Value);     ///< Sets the calibration Slope and logs the change
  void setIntercept(float Value); ///< Sets the calibration Intercept and logs the change
};
