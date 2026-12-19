/*! \file
 *  \brief     LM393 light sensor with analog and digital output
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"
#include "Lights.h"

/**
  \brief LM393 light sensor with analog and digital output
  \details Read every five seconds
*/
class LightSensor : virtual public Common
{
public:
  /** \brief Constructor: sets the input pins and subscribes to the report and five second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the sensor (digital and analog pins) */
  LightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::LightSensorSettings *DefaultSettings);

  void report() override;          ///< Log the last readings in JSON format
  void refresh_FiveSec() override; ///< Takes a new reading
  int getReading();                ///< Latest analog reading: 0 (darkest) to 1023 (brightest)
  char *getReadingText();          ///< Latest analog reading as text (uses ShortMessage)
  bool getDark();                  ///< Digital output: true = dark

  /** \brief Digital output as text
   *  \param UseWords true - "YES" / "NO", false - "1" / "0"
   *  \return Pointer to a shared text buffer */
  char *getDarkText(bool UseWords);

protected:
  Module *Parent; ///< The module this component belongs to

private:
  uint8_t &DigitalPin; ///< D0 - LM393 digital output
  uint8_t &AnalogPin;  ///< A0 - LM393 analog output
  int LightReading = 0; ///< Latest analog reading
  bool Dark = false;    ///< Latest digital reading: true = dark
  int readLight();      ///< Analog reading, inverted so that higher = brighter
};