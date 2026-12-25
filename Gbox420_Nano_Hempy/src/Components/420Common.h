/*! \file
 *  \brief     Abstract base class of every component and module
 *  \details   Gives every object a name, a report function and periodic refresh functions.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include <Arduino.h>
#include <TimeLib.h>         // Keeping track of time
#include "../../Settings.h"  // Loading defaults and storing/reading user settings
#include "../../SerialLog.h" // Global logging functions
#include "../Helpers.h"      // Global helper functions

/** \name Global variables, defined elsewhere
 *  \{
 */
extern char LongMessage[LongMessageLength];   ///< Shared buffer for long texts (reports, JSON messages)
extern char ShortMessage[ShortMessageLength]; ///< Shared buffer for short texts (names, converted numbers)
extern Settings *ModuleSettings;              ///< Pointer to the settings of the current module
extern bool &Debug;                           ///< Reference to the Debug setting: enables extra log messages
extern bool &Metric;                          ///< Reference to the Metric setting: true - metric units, false - imperial units
/** \} */

/**
  \brief Abstract base class of all components and modules (Lights, Fan, DHT sensor..)
  \details Gives every object a name, a report and periodic refresh functions.
  A child class overrides only the refresh functions it needs.
*/
class Common
{
public:
    const __FlashStringHelper *Name; ///< Name of the instance, stored in flash

    /** \brief Checks if lookupName has the form Name_Command
        \param lookupName Text to check, for example "Lights1_On". Has to start with the component name followed by an underscore
        \return True on a match. The text after the underscore is copied to ShortMessage (lookupName may safely point into ShortMessage) */
    bool isThisMine(const char *lookupName);

    /** \brief Returns "Name text", or "Name_text" with UnderscoreSeparator
        \param AppendToEnd Text stored in flash, appended after the Name
        \param UnderscoreSeparator true - separate the Name and AppendToEnd with an underscore, false (default) - use a space
        \return Pointer to ShortMessage containing the combined name
        \attention Overwrites ShortMessage: never pass the result into a snprintf() that writes to ShortMessage, and the AppendToEnd text must not point into it */
    char *getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator = false);

    /** \brief Same as above, but the appended text is stored in RAM
        \param AppendToEnd Text stored in RAM, appended after the Name; must not point into ShortMessage
        \param UnderscoreSeparator true - separate the Name and AppendToEnd with an underscore, false (default) - use a space
        \return Pointer to ShortMessage containing the combined name
        \attention Overwrites ShortMessage, so the result must be consumed before the next call */
    char *getName(const char *AppendToEnd, bool UnderscoreSeparator = false);

    /** \brief Replaces the content of ShortMessage with "Name "
        \attention Overwrites ShortMessage */
    void appendName();

    /** \brief Reports the current state
        \details The base implementation logs only the start of the JSON report: {"Name":{
        \attention Child classes usually replace this with their complete report, every child must implement it */
    virtual void report() = 0;

    /** \brief Called every second
        \details The base implementation does nothing; child classes can override it */
    virtual void refresh_Sec() {}

    /** \brief Called every five seconds
        \details The base implementation does nothing; child classes can override it */
    virtual void refresh_FiveSec() {}

    /** \brief Called every minute
        \details The base implementation does nothing; child classes can override it */
    virtual void refresh_Minute() {}

protected:
    /** \brief Only child classes can construct it
        \param Name Name of the instance, stored in flash: F("..") */
    Common(const __FlashStringHelper *Name);
};