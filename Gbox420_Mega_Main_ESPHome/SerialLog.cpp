#include "SerialLog.h"

///< Logging

static void printIndent(uint8_t Indent)
{
  while (Indent > 0)
  {
    ArduinoSerial.print(F(" "));
    Indent--;
  }
}

void logToSerials(const __FlashStringHelper *ToPrint, bool BreakLine, uint8_t Indent)
{
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
  {
    ArduinoSerial.println();
  }
}

void logToSerials(const char *ToPrint, bool BreakLine, uint8_t Indent)
{
  if (ToPrint == nullptr)
  {
    return;
  }
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
  {
    ArduinoSerial.println();
  }
}

void logToSerials(char *ToPrint, bool BreakLine, uint8_t Indent)
{
  logToSerials(static_cast<const char *>(ToPrint), BreakLine, Indent);
}
