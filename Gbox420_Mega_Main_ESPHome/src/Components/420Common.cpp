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
  if (Debug)
  {
    snprintf_P(ShortMessage, ShortMessageLength, PSTR("Component :%s Object :%S"), lookupName, (PGM_P)Name);
    logToSerials(ShortMessage, true, 0);
  }
  // The text has to start with the component name, followed by _
  size_t NameLength = strlen_P((PGM_P)Name);
  if (strncmp_P(lookupName, (PGM_P)Name, NameLength) != 0 || lookupName[NameLength] != '_')
    return false;

  // Everything after the _ is the command
  const char *Command = lookupName + NameLength + 1;
  if (strlen(Command) > WordLength)
  {
    snprintf_P(ShortMessage, ShortMessageLength, PSTR("Too long:%s"), lookupName);
    logToSerials(ShortMessage, true, 1);
    return false;
  }
  strcpy(ShortMessage, Command);
  return true;
}

void Common::appendName()
{
  strcpy_P(ShortMessage, (PGM_P)Name);
  strcat_P(ShortMessage, PSTR(" "));
}

/** \brief Name followed by a text stored in flash (%S) */
/**
  \brief Returns the name of the caller component
  \param AppendToEnd Appended after the Name
  \param UnderscoreSeparator true - Sparate the name and the AppendToEnd with an underscore, false (default): Use space
*/
char *Common::getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator)
{
  static char ReturnChar[WordLength];
  snprintf_P(ReturnChar, sizeof(ReturnChar), PSTR("%S%c%S"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', (PGM_P)AppendToEnd);
  return ReturnChar;
}

/** \brief Name followed by a text stored in RAM (%s) */
char *Common::getName(const char *AppendToEnd, bool UnderscoreSeparator)
{
  static char ReturnChar[WordLength];
  snprintf_P(ReturnChar, sizeof(ReturnChar), PSTR("%S%c%s"), (PGM_P)Name, UnderscoreSeparator ? '_' : ' ', AppendToEnd);
  return ReturnChar;
}