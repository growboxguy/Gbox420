#pragma once

#define PZEM004_NO_SWSERIAL     ///< Singals to the PZEM004Tv30 module to use HardwareSerial instead of SoftwareSerial
#include <Bonezegei_PZEM004T.h> ///< 3rd party module for the PZEM004T V3.0 power sensor
#include "420Common.h"
#include "420Module.h"

class PowerSensorV3 : virtual public Common
{
public:
  PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort); ///< constructor
  void refresh_FiveSec();
  void report();
  char *getPowerText();
  char *getEnergyText();
  char *getVoltageText();
  char *getCurrentText();
  char *getFrequencyText();
  char *getPowerFactorText();

private:
  Bonezegei_PZEM004T *Sensor; ///< for PZEM004T V3.0 model
  float Power;                ///< Power sensor - W
  float Energy;               ///< Power sensor - Wh Total consumption
  float Voltage;              ///< Power sensor - V
  float Current;              ///< Power sensor - A
  float Frequency;
  float PowerFactor;

protected:
  Module *Parent;
};