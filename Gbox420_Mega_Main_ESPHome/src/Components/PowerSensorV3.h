#pragma once

#include <Bonezegei_PZEM004T.h> ///< Library for the PZEM004T V3.0 power sensor
#include "420Common.h"
#include "420Module.h"

/**
  \brief PZEM004T V3.0 AC power meter on a hardware serial port
  \details Read every five seconds. If the meter does not answer, it is probed only every sixth cycle (30 seconds)
  so the blocking serial timeouts do not stall the main loop.
*/
class PowerSensorV3 : virtual public Common
{
public:
  PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort);
  void report() override;
  void refresh_FiveSec() override; ///< Takes new readings 
  char *getPowerText();
  char *getEnergyText();
  char *getVoltageText();
  char *getCurrentText();
  char *getFrequencyText();
  char *getPowerFactorText();

private:
  static const uint8_t OfflineSkipCycles = 5; ///< Refresh cycles skipped between probes while offline

  Bonezegei_PZEM004T PowerSensor;
  float Power = 0;        ///< W
  float Energy = 0;       ///< Total consumption, kWh
  float Voltage = 0;      ///< V
  float Current = 0;      ///< A
  float Frequency = 0;    ///< Hz
  float PowerFactor = 0;
};
