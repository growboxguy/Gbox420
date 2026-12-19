/*! \file
 *  \brief     Interface for components that respond to commands from ESPHome
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once // header guard, same as the ifndef/define guard  https://en.wikipedia.org/wiki/Pragma_once

#include "../Components/420Common.h"

/**
  \brief Interface for components that respond to commands from ESPHome
  \attention Each component name needs to be unique
  \details Abstract class: children must implement commandEvent()
*/
class Common_Web : virtual public Common
{
public:
  /** \brief Called when an external command arrives from ESPHome
   *  \param Command Command text in the form Name_Command, for example "Lights1_On"
   *  \param Data    Value sent with the command, can be empty
   *  \return true if the command belonged to this component and was handled, false otherwise */
  virtual bool commandEvent(char *Command, char *Data) = 0;

protected:
  /** \brief Constructor, only child classes can construct it
   *  \param Name Name of the instance, stored in flash: F("..") */
  Common_Web(const __FlashStringHelper *Name) : Common(Name) {}

  /** \brief Checks if the command part found by isThisMine() matches a command name
   *  \param cmd Command name stored in flash: PSTR("..")
   *  \return true if ShortMessage (the command part of the last matched command) equals cmd */
  bool isCmd(PGM_P cmd) const { return strcmp_P(ShortMessage, cmd) == 0; }
};