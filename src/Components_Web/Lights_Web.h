/*! \file
 *  \brief     Light controller with PWM dimming and remote commands from ESPHome
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/Lights.h"

/**
  \brief Light controller with PWM dimming - remote commands from ESPHome
  \details Commands:
  - On / Of: light on / off
  - S \<0/1\>: set the light state
  - TOn / TOf: timer on / off
  - T \<0/1\>: set the timer state
  - OnH / OnM / OnT: timer ON hour / minute / time (hhmm)
  - OfH / OfM / OfT: timer OFF hour / minute / time (hhmm)
  - D: toggle the temporary dimming
  - B \<0-100\>: set the brightness
  - DD \<minutes\>: set the temporary dimming duration
*/
class Lights_Web : public Common_Web, public Lights
{
public:
  /** \brief Constructor: creates the Lights and subscribes to the command queue of the module
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The web module this component belongs to
   *  \param DefaultSettings Stored settings of the lights */
  Lights_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::LightsSettings *DefaultSettings);

  /** \brief Handles the commands of the lights
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;
};