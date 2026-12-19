/*! \file
 *  \brief     AirPump controller with remote commands from ESPHome
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/AirPump.h"

/**
  \brief AirPump controller - remote commands from ESPHome
  \details Commands: On (turn on), Of (turn off), S \<0/1\> (set the state)
*/
class AirPump_Web : public Common_Web, public AirPump
{
public:
  /** \brief Constructor: creates the AirPump and subscribes to the command queue of the module
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The web module this component belongs to
   *  \param DefaultSettings Stored settings of the pump */
  AirPump_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::AirPumpSettings *DefaultSettings);

  /** \brief Handles the commands of the air pump
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;
};