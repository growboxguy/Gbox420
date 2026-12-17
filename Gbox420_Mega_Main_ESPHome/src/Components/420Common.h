#pragma once
 
#include <Arduino.h>
#include <TimeLib.h>         // Keeping track of time
#include "../../Settings.h"  ///< Loading defaults and storing/reading user settings
#include "../../SerialLog.h" ///< Global logging functions
#include "../Helpers.h"      ///< Global helper functions
 
///< Global variables, defined elsewhere
extern char LongMessage[LongMessageLength];
extern char ShortMessage[ShortMessageLength];
extern char CurrentTime[WordLength];
extern Settings *ModuleSettings;
extern bool &Debug;
extern bool &Metric;
 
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
      \return True on a match. The Command part is copied to ShortMessage
      \attention lookupName may point into ShortMessage, but only when Debug is off (Debug logging overwrites ShortMessage) */
  bool isThisMine(const char *lookupName);
 
  /** \brief Returns "Name text", or "Name_text" with UnderscoreSeparator
      \return Pointer to ShortMessage
      \attention Overwrites ShortMessage: never pass the result into a snprintf() that writes to ShortMessage, and the AppendToEnd text must not point into it */
  char *getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator = false);
  char *getName(const char *AppendToEnd, bool UnderscoreSeparator = false);
 
  void appendName(); ///< Replaces the content of ShortMessage with "Name "
 
  virtual void report() = 0;        ///< Report the current state, every child must implement it
  virtual void refresh_Sec() {}     ///< Called every second
  virtual void refresh_FiveSec() {} ///< Called every five seconds
  virtual void refresh_Minute() {}  ///< Called every minute
 
protected:
  Common(const __FlashStringHelper *Name); ///< Only child classes can construct it
};
 