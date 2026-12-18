#include "420Common.h"
 
Common::Common(const __FlashStringHelper *Name) : Name(Name)
{
  if (Debug)
  {
    snprintf_P(ShortMessage, ShortMessageLength, PSTR("Initializing %S"), (PGM_P)this->Name);
    logToSerials(ShortMessage, true, 2);
  }
}
 
/**
  \brief Logs the start of the JSON report: {"Name":{
  \attention Child classes usually replace this with their complete report
*/
void Common::report()
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("{\"%S\":{"), (PGM_P)Name);
  logToSerials(ShortMessage, true, 0);
}
 
bool Common::isThisMine(const char *lookupName)
{
  if (Debug) // Printed in pieces: lookupName may live in ShortMessage, writing to it would corrupt the text
  {
    logToSerials(F("Component :"), false, 0);
    logToSerials(lookupName, false, 0);
    logToSerials(F(" Object :"), false, 0);
    logToSerials(Name, true, 0);
  }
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
 
/**
  \brief Returns the name of the caller component followed by a text stored in flash (%S)
  \param AppendToEnd Appended after the Name
  \param UnderscoreSeparator true - Separate the name and the AppendToEnd with an underscore, false (default): Use space
*/
char *Common::getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S%c%S"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', (PGM_P)AppendToEnd);
  return ShortMessage;
}
 
/** \brief Same as above, but the appended text is stored in RAM (%s) */
char *Common::getName(const char *AppendToEnd, bool UnderscoreSeparator)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S%c%s"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', AppendToEnd);
  return ShortMessage;
}
 