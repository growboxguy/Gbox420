/*! \file
 *  \brief     Demo module with ESPHome/Home Assistant command interface
 *  \details   Extends the DemoModule with command handling for ESPHome and Home Assistant.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include "420Module_Web.h"
#include "MainModule_Web.h"

// forward declaration
class DemoComponent_Web;

/**
  \brief Demo module with ESPHome/Home Assistant command interface
  \details Commands:
  - D (toggle Debug)
  - U (toggle Metric units)
  - R (report everything now)

  The demo component (Demo1) handles:
  - B <0/1>     - Set boolean value
  - I <number>  - Set integer value
  - F <number>  - Set float value
  - S           - Play a test sound
  - R           - Report current state
*/
class DemoModule_Web : virtual public Common_Web, virtual public Module_Web
{
public:
  /** \brief Constructor: creates the components and subscribes to queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The Main module that owns this demo module
   *  \param DefaultSettings Stored settings of the Demo module */
  DemoModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::DemoModuleSettings *DefaultSettings);

  DemoComponent_Web *Demo1 = nullptr; ///< Pointer to the demo component

  /** \brief Processes a command received from ESPHome or Home Assistant
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  /** \brief Reports the current state in JSON format to the serial output */
  void report() override;

  void runAll(); ///< Refreshes all components and sends their status to the Serial output

private:
  MainModule *Parent; ///< The Main module that owns this demo module
};
