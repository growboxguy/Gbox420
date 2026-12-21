/*! \file
 *  \brief     Electronic switch like a Relay or MOSFET
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"

/**
  \brief Represents an electronic switch like a Relay or MOSFET
  \details Supports positive logic (HIGH turns the switch on) and negative logic (LOW turns the switch on).
  The switch is not subscribed to any queue, the component that owns it calls its functions.
*/
class Switch : public Common
{
public:
  /** \brief Constructor: sets the pin to the OFF level first, then enables the output (avoids a relay glitch at startup)
   *  \param Name          Name of the instance, stored in flash: F("..")
   *  \param Pin           Pin connected to the switch
   *  \param NegativeLogic true - a LOW signal turns the switch on, false (default) - a HIGH signal turns it on
   *  \param FlipDelay     (ms) How long it takes for the switch to flip over physically, used by the _Wait functions */
  Switch(const __FlashStringHelper *Name, uint8_t Pin, bool NegativeLogic = false, uint16_t FlipDelay = 0);

  void report() override; ///< Log the state of the switch in JSON format

  virtual void turnOn();  ///< Turn the switch on: Sends the signal, but does not wait for the switch to flip over physically
  virtual void turnOff(); ///< Turn the switch off: Sends the signal, but does not wait for the switch to flip over physically
  /** \brief Turns the switch on and waits for it to flip
   *  \details Uses delay(FlipDelay). */
  void turnOn_Wait();

  /** \brief Turns the switch off and waits for it to flip
   *  \details Uses delay(FlipDelay). */
  void turnOff_Wait();

  /** \brief Inverts the current switch state */
  void flip();

  /** \brief Returns the current switch state
   *  \return true if the switch is on */
  bool getState();

  /** \brief Text representation of the current state
   *  \param FriendlyFormat true - "ON" / "OFF", false (default) - "1" / "0"
   *  \return Pointer to a shared text buffer */
  char *getStateText(bool FriendlyFormat = false);

protected:
  uint8_t Pin = 0;            ///< Switch pin
  bool State = false;         ///< true turns the Switch on
  bool NegativeLogic = false; ///< Use Negative logic where LOW signal turns on the Switch.
  uint16_t FlipDelay = 0;     ///< How long it takes for the switch to flip (ms)
};
