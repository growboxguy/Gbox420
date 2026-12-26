/*! \file
 *  \brief     Demo component with remote commands from ESPHome
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/DemoComponent.h"

/**
  \brief Demo component - remote commands from ESPHome
  \details Commands:
  - B <0/1>     - Set boolean value (no value toggles)
  - I <number>  - Set integer value
  - F <number>  - Set float value
  - S           - Play a test sound
  - R           - Report current state
*/
class DemoComponent_Web : public Common_Web, public DemoComponent
{
public:
  /** \brief Constructor: creates the DemoComponent and subscribes to the command queue
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The web module this component belongs to
   *  \param DefaultSettings Stored settings of the demo component */
  DemoComponent_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::DemoComponentSettings *DefaultSettings);

  /** \brief Handles the commands of the demo component
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;
};
