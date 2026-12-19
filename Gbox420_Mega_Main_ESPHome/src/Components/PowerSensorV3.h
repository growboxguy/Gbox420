/*! \file
 *  \brief     PZEM004T V3.0 AC power meter on a hardware serial port
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <Bonezegei_PZEM004T.h> // Library for the PZEM004T V3.0 power sensor
#include "420Common.h"
#include "420Module.h"

/**
  \brief PZEM004T V3.0 AC power meter on a hardware serial port
  \details Read every five seconds. The text getters report an invalid reading as -1.00
*/
class PowerSensorV3 : virtual public Common
{
public:
  /** \brief Constructor: opens the serial port and subscribes to the report and five second refresh queues
   *  \param Name       Name of the instance, stored in flash: F("..")
   *  \param Parent     The module this component belongs to
   *  \param SerialPort Hardware serial port the PZEM004T is connected to (9600 baud) */
  PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort);

  void report() override;          ///< Log the last readings in JSON format
  void refresh_FiveSec() override; ///< Takes new readings
  char *getPowerText();            ///< Power in W as text (uses ShortMessage)
  char *getEnergyText();           ///< Total consumption in kWh as text (uses ShortMessage)
  char *getVoltageText();          ///< Voltage in V as text (uses ShortMessage)
  char *getCurrentText();          ///< Current in A as text (uses ShortMessage)
  char *getFrequencyText();        ///< Frequency in Hz as text (uses ShortMessage)
  char *getPowerFactorText();      ///< Power factor as text (uses ShortMessage)

private:
  Bonezegei_PZEM004T PowerSensor; ///< The PZEM004T library object
  float Power = 0;                ///< W
  float Energy = 0;               ///< Total consumption, kWh
  float Voltage = 0;              ///< V
  float Current = 0;              ///< A
  float Frequency = 0;            ///< Hz
  float PowerFactor = 0;          ///< Power factor of the load
};