#include "420Common.h"

Common::Common(const __FlashStringHelper *Name)
{  
  this->Name = Name;
  /* snprintf_P(ShortMessage, MaxShortTextLength, PSTR("Initializing %S"), (PGM_P)this->Name);
  logToSerials(ShortMessage, true, 2);  */ 
}
/**
 * @brief Report current state in a JSON format to the LongMessage buffer - Append the start of the JSON
 */
void Common::report()
{
  snprintf_P(LongMessage, MaxLongTextLength, PSTR("{\"%S\":{"), (PGM_P)Name);
  logToSerials(LongMessage, true, 0);
}

void Common::refresh_Sec()
{
  /* if (Debug)
  {
    snprintf_P(ShortMessage, MaxShortTextLength, PSTR("1sec - %S"), (PGM_P)Name);
    logToSerials(ShortMessage, true, 0); ///< Prints "COMPONENTNAME - 1sec" to the console
  } */
}

void Common::refresh_FiveSec()
{
/*   if (Debug)
  {
    snprintf_P(ShortMessage, MaxShortTextLength, PSTR("5sec - %S"), (PGM_P)Name);
    logToSerials(ShortMessage, true, 0); ///< Prints "COMPONENTNAME - 5sec" to the console
  } */
}

void Common::refresh_Minute()
{
 /*  if (Debug)
  {
    snprintf_P(ShortMessage, MaxShortTextLength, PSTR("1min - %S"), (PGM_P)Name);
    logToSerials(ShortMessage, true, 0); ///< Prints "COMPONENTNAME - 1min" to the console
  } */
}

bool Common::isThisMine(char const *lookupName) ///< Returns true when the lookupName starts with the Name of the instance followed by _
{
  ///< snprintf_P(ShortMessage, MaxShortTextLength, PSTR("Component :%s Object :%S"), lookupName, (PGM_P)Name);
  ///< logToSerials(ShortMessage, true, 0);

  char *ReturnChar = ShortMessage; ///< return text will be loaded into a global temp buffer
  uint8_t CharacterCount = 0;      // Tracks which character is currently getting compared
  char FlashCurrentChar;           // Character read back from the Flash storage (Name is stored in flash)
  char RAMCurrentChar;             // Character read back from the RAM (lookupName is stored in RAM)

  const char *FlashAddressPointer = (const char PROGMEM *)Name; ///< Get the flash storage address of the first character of Name
  while (1)
  {
    FlashCurrentChar = pgm_read_byte(FlashAddressPointer++); ///< read the current character from the flash and increment the pointer to the next char
    RAMCurrentChar = lookupName[CharacterCount++];           ///< read the character at the same position from the lookupName
    ///< snprintf_P(ShortMessage, MaxShortTextLength, PSTR("%c%c"), FlashCurrentChar, RAMCurrentChar);
    ///< logToSerials(ShortMessage, true, 0);
    if (FlashCurrentChar == '\0')
      break; ///< reached the string termination sign
    if (FlashCurrentChar != RAMCurrentChar)
    {
      ///< logToSerials(F("No match"), true, 0);
      return false; ///< stop the while loop
    }
  }
  if (FlashCurrentChar == '\0' && RAMCurrentChar == '_') ///< End of the Name, _ sign at the lookupName
  {                                                      ///< if instance name is confirmed: continue reading the remaining characters from the lookupName
    int SafetyCount = 0;
    ///< logToSerials(F("Inside second check:"), true, 0);
    while (1)
    {
      RAMCurrentChar = lookupName[CharacterCount++]; ///< read the next lookName character from RAM
      ///< logToSerials(RAMCurrentChar, true, 1);
      *ReturnChar++ = RAMCurrentChar;
      if (RAMCurrentChar == '\0')
        break; ///< reached the string termination sign
      if (SafetyCount++ > MaxWordLength)
      {
        *ReturnChar = '\0';
        snprintf_P(ShortMessage, MaxShortTextLength, PSTR("Too long:%s"), lookupName);
        logToSerials(ShortMessage, true, 1);
        return false;
      }
    }
    return true;
  }
  else
  {
    return false;
  }
}

void Common::appendName(bool ClearBuffer)
{
  if (ClearBuffer)
  {
    memset(&ShortMessage[0], 0, MaxShortTextLength); // blank out the ShortMessage global buffer
  }
  strcpy_P(ShortMessage, (PGM_P)Name);
  strcat_P(ShortMessage, (PGM_P)F(" "));
}

/**
  \brief Returns the name of the caller component
  \param AppendToEnd Appended after the Name
  \param UnderscoreSeparator true - Sparate the name and the AppendToEnd with an underscore, false (default): Use space
*/

char *Common::getName(const __FlashStringHelper *AppendToEnd, bool UnderscoreSeparator)
{
  static char ReturnChar[MaxWordLength] = "";
  strcpy_P(ReturnChar, (PGM_P)Name);
  if (UnderscoreSeparator)
    strcat_P(ReturnChar, (PGM_P)F("_"));
  else
    strcat_P(ReturnChar, (PGM_P)F(" "));
  strcat_P(ReturnChar, (PGM_P)AppendToEnd);
  return ReturnChar;
}

char *Common::getName(char *AppendToEnd, bool UnderscoreSeparator)
{
  static char ReturnChar[MaxWordLength] = "";
  strcpy_P(ReturnChar, (PGM_P)Name);
  if (UnderscoreSeparator)
    strcat_P(ReturnChar, (PGM_P)F("_"));
  else
    strcat_P(ReturnChar, (PGM_P)F(" "));
  strcat(ReturnChar, AppendToEnd);
  return ReturnChar;
}