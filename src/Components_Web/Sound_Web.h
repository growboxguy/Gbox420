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
  \details Commands: E \<0/1\> (sound on/off, no value toggles), EE (easter egg)
*/
class Sound_Web : public Common_Web, public Sound
{
public:
  /** \brief Constructor: creates the Sound and subscribes to the command queue of the module
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The web module this component belongs to
   *  \param DefaultSettings Stored settings of the buzzer */
  Sound_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::SoundSettings *DefaultSettings);

  /** \brief Handles the commands of the buzzer
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command, empty toggles the sound for the E command
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  void refresh_Sec() override; ///< Plays the queued sounds, then the easter egg if it was requested
  void playEE();               ///< Queues the easter egg melody, played at the next one second refresh

private:
  void EE();                                 ///< Plays the easter egg melody. Blocking, resets the watchdog after every note
  bool PlayEE = false;                       ///< true - the easter egg is queued
  static const int melody[] PROGMEM;         ///< Easter egg: note frequencies in Hz, 0 is a rest. Stored in flash
  static const uint8_t tempo[] PROGMEM;      ///< Easter egg: note durations as 1000 / value milliseconds. Stored in flash
};