/*! \file
 *  \brief     Implementation of the Common base class, documented in 420Common.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "420Common.h"

Common::Common(const __FlashStringHelper *Name) : Name(Name)
{
  if (Debug)
  {
    snprintf_P(ShortMessage, ShortMessageLength, PSTR("Initializing %S"), (PGM_P)this->Name);
    logToSerials(ShortMessage, true, 2);
  }
}

void Common::report()
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("{\"%S\":{"), (PGM_P)Name);
  logToSerials(ShortMessage, true, 0);
}

bool Common::isThisMine(const char *lookupName)
{
  // The text has to start with the component name, followed by _
  size_t NameLength = strlen_P((PGM_P)Name);
  if (strncmp_P(lookupName, (PGM_P)Name, NameLength) != 0 || lookupName[NameLength] != '_')
    return false;

  // Everything after the _ is the command
  const char *Command = lookupName + NameLength + 1;
  size_t CommandLength = strlen(Command);
  if (CommandLength > WordLength) // ShortMessageLength has to be larger than WordLength
  {
    logToSerials(F("Too long:"), false, 1);
    logToSerials(lookupName, true, 0);
    return false;
  }
  memmove(ShortMessage, Command, CommandLength + 1); // memmove: safe even if lookupName points into ShortMessage
  return true;
}

void Common::appendName()
{
  strlcpy_P(ShortMessage, (PGM_P)Name, ShortMessageLength);
  strlcat_P(ShortMessage, PSTR(" "), ShortMessageLength);
}

char *Common::getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S%c%S"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', (PGM_P)AppendToEnd);
  return ShortMessage;
}

char *Common::getName(const char *AppendToEnd, bool UnderscoreSeparator)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S%c%s"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', AppendToEnd);
  return ShortMessage;
}