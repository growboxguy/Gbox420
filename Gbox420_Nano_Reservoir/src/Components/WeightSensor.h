/*! \file
 *  \brief     Weight sensor: load cell with an HX711 amplifier
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include <HX711.h>
#include "420Common.h"
#include "420Module.h"
#include "Sound.h"

/**
  \brief Weight sensor load cell with an HX711 amplifier
  \details Read every five seconds. Taring and calibration take a second, so they are requested with a flag
  (tareRequest(), triggerCalibration()) and run at the next five second refresh.
  The scale and offset are references to the stored settings. Changes update the in-memory settings and are saved
  to the EEPROM at the next one-minute refresh.
*/
class WeightSensor : virtual public Common
{
public:
  /** \brief Constructor: starts the HX711, applies the stored scale and offset and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (pins, scale, offset) */
  WeightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::WeightSensorSettings *DefaultSettings);

  /** \brief Runs the requested tare / calibration, then takes a new reading */
  void refresh_FiveSec() override;

  /** \brief Logs the weight in JSON format */
  void report() override;

  /** \brief Reads the sensor
   *  \details Waits up to 500 ms for the HX711. When it does not answer the previous weight is kept
   *  \return The weight in kg or lbs, limited to -999.99 .. 999.99 */
  float readWeight();

  /** \brief Returns the latest reading without reading the sensor
   *  \return Weight in kg or lbs */
  float getWeight();

  /** \brief Latest weight as text
   *  \param FriendlyFormat true - with a unit (kg / lbs), false (default) - number only
   *  \return Pointer to ShortMessage containing the weight with two decimals */
  char *getWeightText(bool FriendlyFormat = false);

  /** \brief Requests a tare at the next five-second refresh
   *  \details The current weight is set as zero when the requested tare runs. */
  void tareRequest();

  /** \brief Request to calibrate the scale with a known weight on it, applied at the next five second refresh
   *  \param NewKnownWeight The weight placed on the scale, has to be above 0 */
  void triggerCalibration(float NewKnownWeight);

  /** \brief Sets the calibration value
   *  \param NewScale Raw reading of one unit of weight */
  void setScale(float NewScale);

  float &Scale; ///< Calibration value: raw reading of one unit of weight
  long &Offset; ///< Raw reading at no weight on the scale

protected:
  Module *Parent; ///< The module this component belongs to
  HX711 Sensor;   ///< The HX711 library object

  float Weight = 0.0; ///< Latest reading

  /** \brief Tares the scale
   *  \details Takes about a second; cannot be called directly from a command handler because the response could time out. */
  void tare();

  /** \brief Calibrates the scale using KnownWeight
   *  \details Takes about a second; cannot be called directly from a command handler because the response could time out. */
  void calibrate();

  float KnownWeight = 1.0;         ///< Weight used for the requested calibration
  bool TareRequested = false;      ///< Signals to tare the scale
  bool CalibrateRequested = false; ///< Signals to calibrate the scale

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};
