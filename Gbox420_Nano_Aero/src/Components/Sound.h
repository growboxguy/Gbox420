/*! \file
 *  \brief     Sound feedback using a piezo buzzer
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"

/**
  \brief Sound feedback using a piezo buzzer
  \details Sounds are queued with a flag and played at the next one second refresh when sound is enabled.
  The constructor also checks the initial flags immediately.
*/
class Sound : virtual public Common
{
public:
  /** \brief Constructor: registers itself as the sound feedback of the module and subscribes to the report and one second refresh queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param Parent          The module this component belongs to, its SoundFeedback pointer is set to this object
   *  \param DefaultSettings Stored settings of the buzzer (pin and enabled state) */
  Sound(const __FlashStringHelper *Name, Module *Parent, Settings::SoundSettings *DefaultSettings);

  void report() override;      ///< Log the enabled state in JSON format
  void refresh_Sec() override; ///< Plays the queued sounds

  /** \brief Plays the queued sounds and clears the request flags */
  void checkEvents();

  /** \brief Queues the rising two tone beep */
  void playOnSound();

  /** \brief Queues the falling two tone beep */
  void playOffSound();

  /** \brief Queues the on or off sound
   *  \param State true - rising (on) sound, false - falling (off) sound */
  void playOnOffSound(bool State);

  /** \brief Enables or disables the sounds, queues the matching sound flag and logs the change
   *  \details Sounds play only while enabled.
   *  \param State true - Enabled, false - Disabled */
  void setSoundOnOff(bool State);

  /** \brief Gets the sound enabled state
   *  \return true if sounds are enabled, false otherwise */
  bool getEnabledState();

  /** \brief Gets the sound enabled state as text
   *  \return "1" or "0", stored in ShortMessage */
  char *getEnabledStateText();

protected:
  uint8_t &Pin;             ///< Piezo positive (+) pin, through a 330Ω resistor
  bool &Enabled;            ///< Sound ON or OFF
  bool PlayOnSound = true;  ///< Queued on sound, true at startup to play both
  bool PlayOffSound = true; ///< Queued off sound, true at startup to play both

  /** \brief Plays the rising two tone beep */
  void OnSound();

  /** \brief Plays the falling two tone beep */
  void OffSound();

  /** \brief Plays a tone with the piezo buzzer. Blocking: the program waits until the tone ends
   *  \param Frequency Tone frequency in Hz, 0 plays nothing
   *  \param Length    Tone length in milliseconds */
  void buzz(uint32_t Frequency, uint32_t Length);
};