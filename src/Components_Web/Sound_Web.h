/*! \file
 *  \brief     Sound feedback buzzer with remote commands from ESPHome
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common_Web.h"
#include "../Modules_Web/420Module_Web.h"
#include "../Components/Sound.h"

/**
  \brief Sound feedback buzzer - remote commands from ESPHome
  \details Command: E \<0/1\> (sound on/off, no value toggles)
*/
class Sound_Web : public Common_Web, public Sound
{
public:
  /** \brief Constructor: creates the Sound and subscribes to the command queue of the module
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to
   *  \param DefaultSettings Stored settings of the buzzer */
  Sound_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::SoundSettings *DefaultSettings);

  /** \brief Handles the commands of the buzzer
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command, empty toggles the sound for the E command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  void refresh_Sec() override; ///< Plays the queued sounds

};