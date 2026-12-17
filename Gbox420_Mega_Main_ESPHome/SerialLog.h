#pragma once

/*!
 *  \brief     Logging to the Arduino Serial output
 *  \details   Templates handle multiple variable types (int, float, char, bool, String..)
 */

#include "Arduino.h"

extern HardwareSerial &ArduinoSerial;

/** @brief Prints the leading spaces of a log line */
void printIndent(uint8_t Indent);

/** @brief Logs a Flash string, e.g. logToSerials(F("System Initialized"), true, 0); */
void logToSerials(const __FlashStringHelper *ToPrint, bool BreakLine = true, uint8_t Indent = 3);

/** @brief Logs a null-terminated RAM string */
void logToSerials(const char *ToPrint, bool BreakLine = true, uint8_t Indent = 3);

/** @brief Needed so that char buffers don't match the pointer template and print one character */
inline void logToSerials(char *ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  logToSerials(static_cast<const char *>(ToPrint), BreakLine, Indent);
}

/** @brief Logs any other printable value (int, float, bool, String...) */
template <class T>
void logToSerials(const T &ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
    ArduinoSerial.println();
}

/** @brief Logs the value a non-char pointer points to */
template <class T>
void logToSerials(T *ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  if (ToPrint != nullptr)
    logToSerials(*ToPrint, BreakLine, Indent);
}