/*! \file
 *  \brief     Logging to the Arduino Serial output
 *  \details   The overloaded logToSerials() functions print Flash strings (F("text")), RAM strings and any other printable value (int, float, bool, String..).
 *             Every log line is sent to ESPHome over Serial0, where it is classified by its shape:
 *              - A line that starts with { and ends with } is a JSON report and is forwarded to the Home Assistant sensors
 *              - Any other line is a plain text message and is forwarded to the message log
 *
 *             Plain text log lines should therefore never start with { and end with }.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */

#pragma once

#include "Arduino.h"

extern HardwareSerial &ArduinoSerial; ///< Serial port used for logging, defined in the main sketch (Serial0: connected to ESPHome and to the USB port)

/**
 * \brief Prints the leading spaces of a log line
 * \param Indent Number of spaces to print
 */
void printIndent(uint8_t Indent);

/**
 * \brief Logs a text stored in Flash memory
 * \details Use it with the F() macro, so the text does not use up the limited RAM: logToSerials(F("System Initialized"), true, 0);
 * \param ToPrint   Text to log, stored in Flash
 * \param BreakLine true: Ends the log line with a new line
 * \param Indent    Number of spaces printed in front of the text
 */
void logToSerials(const __FlashStringHelper *ToPrint, bool BreakLine = true, uint8_t Indent = 3);

/**
 * \brief Logs a null-terminated text stored in RAM
 * \details Does nothing if ToPrint is a null pointer
 * \param ToPrint   Text to log, stored in RAM
 * \param BreakLine true: Ends the log line with a new line
 * \param Indent    Number of spaces printed in front of the text
 */
void logToSerials(const char *ToPrint, bool BreakLine = true, uint8_t Indent = 3);

/**
 * \brief Logs a null-terminated text stored in RAM (non-const version)
 * \details Needed so that char buffers (like LongMessage and ShortMessage) do not match the pointer template and print only one character
 * \param ToPrint   Text to log, stored in RAM
 * \param BreakLine true: Ends the log line with a new line
 * \param Indent    Number of spaces printed in front of the text
 */
inline void logToSerials(char *ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  logToSerials(static_cast<const char *>(ToPrint), BreakLine, Indent);
}

/**
 * \brief Logs any other printable value (int, float, bool, String...)
 * \tparam T Type of the value, anything the Arduino Print class can print
 * \param ToPrint   Value to log
 * \param BreakLine true: Ends the log line with a new line
 * \param Indent    Number of spaces printed in front of the value
 */
template <class T>
void logToSerials(const T &ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  printIndent(Indent);
  ArduinoSerial.print(ToPrint);
  if (BreakLine)
    ArduinoSerial.println();
}

/**
 * \brief Logs the value a non-char pointer points to
 * \details Does nothing if ToPrint is a null pointer
 * \tparam T Type the pointer points to
 * \param ToPrint   Pointer to the value to log
 * \param BreakLine true: Ends the log line with a new line
 * \param Indent    Number of spaces printed in front of the value
 */
template <class T>
void logToSerials(T *ToPrint, bool BreakLine = true, uint8_t Indent = 3)
{
  if (ToPrint != nullptr)
    logToSerials(*ToPrint, BreakLine, Indent);
}