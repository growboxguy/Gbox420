/*! \file
 *  \brief     TDS (total dissolved solids) sensor with an analog output
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"
#include "WaterTempSensor.h"

/**
  \brief Analog TDS sensor measuring the nutrient concentration of the reservoir
  \details Read every minute. The sensor is only powered while taking a reading, otherwise it disturbs the pH readings.
  When a WaterTempSensor is passed to the constructor the reading is compensated for the water temperature.
*/
class TDSSensor : virtual public Common
{
public:
  /** \brief Constructor: sets the pins and subscribes to the report and one minute refresh queues. No temperature compensation
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (analog and power pins) */
  TDSSensor(const __FlashStringHelper *Name, Module *Parent, Settings::TDSSensorSettings *DefaultSettings);

  /** \brief Constructor with temperature compensation
   *  \param Name             Name of the instance, stored in flash: F("..")
   *  \param Parent           The module this component belongs to
   *  \param DefaultSettings  Stored settings of the sensor (analog and power pins)
   *  \param WaterTempSensor1 Water temperature sensor used to compensate the reading */
  TDSSensor(const __FlashStringHelper *Name, Module *Parent, Settings::TDSSensorSettings *DefaultSettings, WaterTempSensor *WaterTempSensor1);

  void refresh_Minute() override; ///< Takes a new reading
  void report() override;         ///< Log the TDS in JSON format
  float getTDS();                 ///< Latest TDS in ppm, limited to -9999.99 .. 9999.99

  /** \brief Latest TDS as text
   *  \param FriendlyFormat true - with the "ppm" unit, false (default) - number only
   *  \return Pointer to ShortMessage containing the TDS with two decimals */
  char *getTDSText(bool FriendlyFormat = false);

protected:
  Module *Parent;                              ///< The module this component belongs to
  WaterTempSensor *WaterTempSensor1 = nullptr; ///< Optional water temperature sensor used for the temperature compensation
  uint8_t &Pin;                                ///< A port - Analog TDS reading
  uint8_t &PowerPin;                           ///< + port - Power to the module is provided by an Arduino I/O pin (analog or digital). Up to 40mA supported (KS0429 needs 6mA). The module is only powered on while taking a reading - Else it messes with pH readings
  float TDS = 0.0;                             ///< Latest TDS in ppm

  /** \brief Powers the sensor, takes a reading and calculates the TDS
   *  \param ShowRaw true - also log the raw analog reading */
  void updateTDS(bool ShowRaw);
};
