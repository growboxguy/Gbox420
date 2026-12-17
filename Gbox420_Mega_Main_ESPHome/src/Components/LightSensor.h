#pragma once

#include "420Common.h"
#include "420Module.h"
#include "Lights.h"

/**
  \brief LM393 light sensor with analog and digital output
  \details Read every five seconds. Calibration measures the light source in darkness and at 0,10..100%.
*/
class LightSensor : virtual public Common
{
public:
  LightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::LightSensorSettings *DefaultSettings, Lights *LightSource);

  void report() override;
  void refresh_FiveSec() override;
  void triggerCalibration();     ///< Calibrate at the next refresh
  void getCalibrationReadings(); ///< Writes the calibration readings to LongMessage as JSON
  int getReading();              ///< Latest analog reading: 0 (darkest) to 1023 (brightest)
  char *getReadingText();
  bool getDark(); ///< Digital output: true = dark
  char *getDarkText(bool UseWords);

protected:
  Module *Parent;

private:
  static const uint16_t CalibrationDelayMs = 250; ///< Time for the LED driver to adjust
  static const uint8_t ReadingCount = 12;         ///< Darkness + 11 brightness steps

  Lights *LightSource; ///< The light used during calibration
  uint8_t &DigitalPin; ///< D0 - LM393 digital output
  uint8_t &AnalogPin;  ///< A0 - LM393 analog output
  int LightReading = 0;
  bool Dark = false;
  bool CalibrateRequested = false;
  int Readings[ReadingCount] = {}; ///< Calibration readings, [0] is darkness

  void calibrate(); ///< Blocks for about 3 seconds
  int readLight();  ///< Analog reading, inverted so that higher = brighter
};