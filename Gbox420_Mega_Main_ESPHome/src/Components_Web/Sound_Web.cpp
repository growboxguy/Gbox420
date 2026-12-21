/*! \file
 *  \brief     Implementation of the Sound_Web class, documented in Sound_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "Sound_Web.h"

Sound_Web::Sound_Web(const __FlashStringHelper *Name, Module_Web *Parent, Settings::SoundSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), Sound(Name, Parent, DefaultSettings)
{
  Parent->addToCommandQueue(this); // Parent->SoundFeedback is already set by the Sound constructor
}

void Sound_Web::refresh_Sec()
{
  Sound::refresh_Sec();  
}

bool Sound_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("E")))
  {
    bool HasValue = Data != nullptr && Data[0] != '\0';
    setSoundOnOff(HasValue ? toBool(Data) : !Enabled); // No value: toggle
  }  
  else
    return false;

  return true;
}