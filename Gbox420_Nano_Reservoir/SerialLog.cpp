/*! \file
 *  \brief     Implementation of the Serial logging functions
 *  \details   The functions are documented in SerialLog.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */

#include "SerialLog.h"

void printIndent(uint8_t Indent)
{
  while (Indent-- > 0)
    ArduinoSerial.print(' ');
}

void logToSerials(const __FlashStringHelper *ToPrint, bool BreakLine, uint8_t Indent)
{
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
    ArduinoSerial.println();
}

void logToSerials(const char *ToPrint, bool BreakLine, uint8_t Indent)
{
  if (ToPrint == nullptr)
    return;
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
    ArduinoSerial.println();
}