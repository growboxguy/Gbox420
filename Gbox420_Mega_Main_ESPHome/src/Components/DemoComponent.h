/*! \file
 *  \brief     Demo component for testing and development
 *  \details   A sample component that demonstrates the Gbox420 component architecture.
 *             Shows how to handle different data types (bool, int, float), play sounds,
 *             log debug messages and report JSON to Home Assistant.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Demo component for testing and development
  \details A sample component that demonstrates the Gbox420 architecture:
  - Sound feedback (on/off sounds)
  - Debug logging
  - Data type handling (bool, int, float)
  - JSON reporting to Home Assistant
  - Periodic refresh functions

  Commands (via DemoComponent_Web):
  - B <0/1>     - Set boolean value
  - I <number>  - Set integer value
  - F <number>  - Set float value
  - S           - Play a test sound
  - R           - Report current state
*/
class DemoComponent : virtual public Common
{
public:
  /** \brief Constructor: subscribes to report and refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the demo component */
  DemoComponent(const __FlashStringHelper *Name, Module *Parent, Settings::DemoComponentSettings *DefaultSettings);

  void report() override;          ///< Log the current state in JSON format
  void refresh_Sec() override;     ///< Called every second
  void refresh_FiveSec() override; ///< Called every five seconds

  /** \brief Sets the boolean value
   *  \param Value New boolean value */
  void setBoolValue(bool Value);

  /** \brief Sets the integer value
   *  \param Value New integer value */
  void setIntValue(int Value);

  /** \brief Sets the float value
   *  \param Value New float value */
  void setFloatValue(float Value);

  /** \brief Plays a test sound sequence */
  void playTestSound();

  /** \brief Gets the boolean value
   *  \return Current boolean value */
  bool getBoolValue();

  /** \brief Gets the integer value
   *  \return Current integer value */
  int getIntValue();

  /** \brief Gets the float value
   *  \return Current float value */
  float getFloatValue();

  /** \brief Gets the boolean value as text
   *  \return "1" or "0", stored in ShortMessage */
  char *getBoolValueText();

  /** \brief Gets the integer value as text
   *  \return Integer as text, stored in ShortMessage */
  char *getIntValueText();

  /** \brief Gets the float value as text
   *  \return Float as text with 2 decimals, stored in ShortMessage */
  char *getFloatValueText();

  /** \brief Gets a simulated CPU temperature
   *  \return Temperature in Celsius */
  float getCpuTemperature();

  /** \brief Gets the uptime in seconds
   *  \return Uptime in seconds */
  unsigned long getUptime();

protected:
  Module *Parent; ///< The module this component belongs to

  // Demo values (not stored in EEPROM, just for testing)
  bool BoolValue = false;      ///< Demo boolean value
  int IntValue = 0;            ///< Demo integer value
  float FloatValue = 0.0f;     ///< Demo float value
  unsigned long StartTime = 0; ///< Timestamp when the component was created

  /** \brief Plays a sound using the module's sound feedback
   *  \param State true - on sound, false - off sound */
  void playSound(bool State);
};
