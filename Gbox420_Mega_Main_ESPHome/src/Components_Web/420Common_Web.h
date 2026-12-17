#pragma once ///< header guard, same as the ifndef/define guard  https://en.wikipedia.org/wiki/Pragma_once

#include "../Components/420Common.h"

/**
  \brief Interface for components that respond to commands from ESPHome
  \attention Each component name needs to be unique
  \details Abstract class: children must implement commandEvent()
*/
class Common_Web : virtual public Common
{
public:
  virtual bool commandEvent(char *Command, char *Data) = 0; ///< Called when an external command arrives from ESPHome

protected:
  Common_Web(const __FlashStringHelper *Name) : Common(Name) {}
  bool isCmd(PGM_P cmd) const { return strcmp_P(ShortMessage, cmd) == 0; }
};