/*! \file
 *  \brief     Sound feedback using a piezo buzzer
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Sound feedback using a piezo buzzer
  \details Sounds are queued with a flag and played at the next one second refresh.
*/
class Sound : virtual public Common
{
public:
  /** \brief Constructor: registers itself as the sound feedback of the module and subscribes to the report and one second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to, its SoundFeedback pointer is set to this object
   *  \param DefaultSettings Stored settings of the buzzer (pin and enabled state) */
  Sound(const __FlashStringHelper *Name, Module *Parent, Settings::SoundSettings *DefaultSettings);

  void report() override;       ///< Log the enabled state in JSON format
  void refresh_Sec() override;  ///< Plays the queued sounds
  void checkEvents();           ///< Plays the queued sounds
  void playOnSound();           ///< Queues the rising two tone beep
  void playOffSound();          ///< Queues the falling two tone beep

  /** \brief Queues the on or off sound
   *  \param State true - rising (on) sound, false - falling (off) sound */
  void playOnOffSound(bool State);

  /** \brief Enables or disables the sounds, plays the matching sound and logs the change
   *  \param State true - Enabled, false - Disabled */
  void setSoundOnOff(bool State);

  /** \brief Returns whether sounds are enabled
   *  \return true if sounds are enabled */
  bool getEnabledState();

  /** \brief Returns the enabled state as text
   *  \return Pointer to ShortMessage */
  char *getEnabledStateText();

protected:
  uint8_t &Pin;            ///< Piezo positive (+) pin, through a 330Ω resistor
  bool &Enabled;           ///< Sound ON or OFF
  bool PlayOnSound = true; ///< Queued on sound, true at startup to play both
  bool PlayOffSound = true; ///< Queued off sound, true at startup to play both

  void OnSound();  ///< Rising two tone beep
  void OffSound(); ///< Falling two tone beep

  /** \brief Plays a tone with the piezo buzzer. Blocking: the program waits until the tone ends
   *  \param Frequency Tone frequency in Hz, 0 plays nothing
   *  \param Length    Tone length in milliseconds */
  void buzz(uint32_t Frequency, uint32_t Length);
};