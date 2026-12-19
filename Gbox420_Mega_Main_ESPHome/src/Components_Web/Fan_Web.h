/*! \file
 *  \brief     Two speed fan controller with remote commands from ESPHome
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/Fan.h"

/**
  \brief Fan controller (2 speed) - remote commands from ESPHome
  \details Commands: O (off), L (low speed), H (high speed)
*/
class Fan_Web : public Common_Web, public Fan
{
public:
  /** \brief Constructor: creates the Fan and subscribes to the command queue of the module
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The web module this component belongs to
   *  \param DefaultSettings Stored settings of the fan */
  Fan_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::FanSettings *DefaultSettings);

  /** \brief Handles the commands of the fan
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command, not used
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;
};