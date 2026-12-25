/** \file
 *  \brief     Set of common functions any class can use
 *  \details   Number conversions are written into the ShortMessage global char array.
 *             Status and state names (ON/OFF, IDLE..) use a separate label buffer, so they can be printed into ShortMessage.
 *  \attention Functions returning text use shared buffers: the result is overwritten by the next call of the same kind.
 *             Do not use two results of the same kind in one snprintf() call.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include <Arduino.h>
#include <TimeLib.h> // Keeping track of time
#include <avr/wdt.h> // Watchdog timer
#include "../SerialLog.h"
#include "../Settings.h" // Storing/reading defaults

/** \name State machine - Defining possible states
 *  Every state enum is stored in 1 byte, so it can be sent over the wireless link unchanged.
 *  \{
 */

/** \brief States of a waste reservoir */
enum class WasteReservoirStates : uint8_t
{
  FULL,    ///< The reservoir is full, it needs to be emptied
  IDLE,    ///< The reservoir has free capacity and is not reserved
  RESERVED ///< The reservoir is reserved for a module that is currently draining into it
};

/** \brief States of a water pump */
enum class WaterPumpStates : uint8_t
{
  DISABLED, ///< The pump is disabled and will not start
  IDLE,     ///< The pump is enabled, but not running
  RUNNING   ///< The pump is running
};

/** \brief States of a Hempy bucket */
enum class HempyStates : uint8_t
{
  DISABLED, ///< Watering is disabled
  IDLE,     ///< Waiting for the bucket to dry out
  WATERING, ///< The pump is adding water to the bucket
  DRAINING, ///< Waiting for the excess water to drain out of the bucket
  DRY       ///< The bucket is dry, it needs watering
};

/** \brief States of a pressure pump */
enum class PressurePumpStates : uint8_t
{
  DISABLED,    ///< The pump is disabled and will not start
  IDLE,        ///< The pump is enabled, but not running
  PRIMING,     ///< The pump is running with the bypass open to remove air from the lines
  RUNNING,     ///< The pump is building pressure
  BLOWOFF,     ///< The pressure is being released
  MIX,         ///< The pump is circulating the reservoir to mix it
  BYPASSCLOSE, ///< The bypass valve is closing
  BYPASSOPEN   ///< The bypass valve is opening
};

/** \brief States of an aeroponics system that has a pressure tank */
enum class AeroTankStates : uint8_t
{
  DISABLED,  ///< Spraying is disabled
  IDLE,      ///< Waiting for the next spray
  SPRAY,     ///< The spray solenoid is open
  STOPSPRAY, ///< The spray solenoid is closing
  RELEASE,   ///< The pressure is being released from the tank
  REFILL,    ///< The pressure tank is being refilled
  DRAIN,     ///< The pressure tank is being drained
  MIX        ///< The reservoir is being mixed
};

/** \brief States of an aeroponics system without a pressure tank */
enum class AeroNoTankStates : uint8_t
{
  DISABLED, ///< Spraying is disabled
  IDLE,     ///< Waiting for the next spray
  PRIMING,  ///< The pump is priming before the spray
  SPRAY,    ///< The pump is running and the spray solenoid is open
  RELEASE,  ///< The pressure is being released
  MIX       ///< The reservoir is being mixed
};

/** \brief States of the light controller with PWM dimming */
enum class LightStates : uint8_t
{
  TURNEDOFF, ///< The light is off
  TURNEDON,  ///< The light is on at full brightness
  FADEIN,    ///< The brightness is gradually increasing
  FADEOUT,   ///< The brightness is gradually decreasing
  DIMMED     ///< The light is on at a reduced brightness
};

/** \} */

extern Settings *ModuleSettings; ///< Pointer to the settings of the current module
extern bool &Debug;              ///< Reference to the Debug setting: enables extra log messages
extern bool &Metric;             ///< Reference to the Metric setting: true - metric units (°C, bar, kg), false - imperial units (°F, psi, lbs)

/** \brief Gets the amount of free RAM
 *  \return Free bytes between the heap and the stack
 */
int getFreeMemory();

/** \name Unit conversions
 *  The conversion direction follows the Metric setting: the input is expected in the other unit system and the
 *  result is returned in the unit system currently selected. Results are rounded to 2 decimals.
 *  \{
 */

/** \brief Converts a temperature between °F and °C
 *  \param Value Metric: temperature in °F. Imperial: temperature in °C
 *  \return Metric: temperature in °C. Imperial: temperature in °F
 */
float convertBetweenTempUnits(float Value);

/** \brief Converts a pressure between psi and bar
 *  \param Value Metric: pressure in psi. Imperial: pressure in bar
 *  \return Metric: pressure in bar. Imperial: pressure in psi
 */
float convertBetweenPressureUnits(float Value);

/** \brief Converts a weight between lbs and kg
 *  \param Value Metric: weight in lbs. Imperial: weight in kg
 *  \return Metric: weight in kg. Imperial: weight in lbs
 */
float convertBetweenWeightUnits(float Value);

/** \} */

/** \brief Appends a JSON key-value pair to LongMessage
 *  \details Adds `,"<Key><Suffix>":"<Value>"` at the end of LongMessage. The output is truncated if it does not fit; nothing is added when the buffer is already full.
 *  \param Key    Name of the field, stored in flash: F("..")
 *  \param Value  Value of the field
 *  \param Suffix Optional text appended to the key (for example a module or channel number)
 */
void appendField(const __FlashStringHelper *Key, const char *Value, const char *Suffix = "");

/** \brief Appends a space and a text to LongMessage
 *  \param Text Text to append, truncated if it does not fit into LongMessage
 */
void appendText(const char *Text);

/** \brief printf style append to LongMessage
 *  \details Never overflows LongMessage, the output is truncated instead.
 *  \param Format printf format string, has to be stored in flash: PSTR("..")
 *  \param ...    Values referenced by the format string
 */
void appendFormat_P(PGM_P Format, ...);

/** \brief Parses a time given as "hhmm" (example: 0420)
 *  \param Text   Null terminated text, exactly 4 digits
 *  \param Hour   [out] Hour (0-23). Left untouched when the input is invalid
 *  \param Minute [out] Minute (0-59). Left untouched when the input is invalid
 *  \return true if the text was a valid time, false otherwise
 */
bool parseTime(const char *Text, uint8_t &Hour, uint8_t &Minute);

/** \brief Parses a time sync command: "TIME:" followed by 6 numbers separated by colons
 *  \details Format: TIME:yyyy:mm:dd:hh:mm:ss (24h). Trailing text after the sixth number is ignored.
 *  \param Text   Null terminated command text, for example "TIME:2026:12:19:14:30:05"
 *  \param Values [out] The 6 parsed numbers: Values[0] year, [1] month, [2] day, [3] hour, [4] minute, [5] second. Each number can have up to 4 digits
 *  \return true if the command was valid, false otherwise. Values may be partially written when false is returned
 */
bool parseTimeCommand(const char *Text, int Values[6]);

/** \name Numbers to text
 *  The result is written into the shared ShortMessage buffer, it is overwritten by the next call.
 *  \{
 */

/** \brief Copies a flash stored text into ShortMessage
 *  \details Not every external library supports __FlashStringHelper, this converts it to a RAM stored char *
 *  \param FlashText Text stored in flash: F("..")
 *  \return Pointer to ShortMessage
 */
char *toText(const __FlashStringHelper *FlashText);

/** \brief Converts an integer to text
 *  \param Number Integer to convert
 *  \return Pointer to ShortMessage
 */
char *toText(int Number);

/** \brief Converts a long integer to text
 *  \param Number Long integer to convert
 *  \return Pointer to ShortMessage
 */
char *toText(long Number);

/** \brief Converts an unsigned long integer to text
 *  \param Number Unsigned long integer to convert
 *  \return Pointer to ShortMessage
 */
char *toText(unsigned long Number);

/** \brief Converts an unsigned integer to text
 *  \param Number Unsigned integer to convert
 *  \return Pointer to ShortMessage
 */
char *toText(unsigned int Number);

/** \brief Converts a float to text with two decimals
 *  \param Number Number to convert; NaN is reported as -1.00
 *  \return Pointer to ShortMessage
 */
char *toText(float Number);

/** \brief Converts a double to text with two decimals
 *  \param Number Number to convert; NaN is reported as -1.00
 *  \return Pointer to ShortMessage
 */
char *toText(double Number);

/** \brief Joins two integers with a separator
 *  \param Number1 First integer
 *  \param Separator Text placed between the numbers
 *  \param Number2 Second integer
 *  \return Pointer to ShortMessage, for example "1/2"
 */
char *toText(int Number1, const char *Separator, int Number2);

/** \brief Joins two floats with a separator
 *  \param Number1 First number
 *  \param Separator Text placed between the numbers
 *  \param Number2 Second number; NaN is reported as -1.00
 *  \return Pointer to ShortMessage with both numbers formatted to two decimals
 */
char *toText(float Number1, const char *Separator, float Number2);

/** \brief Float to text with 6 decimals
 *  \param Number Number to convert, an invalid (NaN) number is reported as -1
 *  \return Pointer to ShortMessage
 */
char *toText_floatDecimals(float Number);

/** \brief Time to text in hh:mm format
 *  \param Hour   Hour (0-23)
 *  \param Minute Minute (0-59)
 *  \return Pointer to ShortMessage, example: "04:20"
 */
char *toText_time(uint8_t Hour, uint8_t Minute);

/** \brief Converts a temperature to text with a unit
 *  \param Temp Temperature to convert
 *  \return Pointer to ShortMessage with C or F, depending on Metric
 */
char *toText_temp(float Temp);

/** \brief Converts a pressure to text with a unit
 *  \param Pressure Pressure to convert
 *  \return Pointer to ShortMessage with bar or psi, depending on Metric
 */
char *toText_pressure(float Pressure);

/** \brief Converts a weight to text with a unit
 *  \param Weight Weight to convert
 *  \return Pointer to ShortMessage with kg or lbs, depending on Metric
 */
char *toText_weight(float Weight);

/** \brief Converts a float to a percentage
 *  \param Number Number to convert
 *  \return Pointer to ShortMessage with a % sign
 */
char *toText_percentage(float Number);

/** \brief Converts an integer to a percentage
 *  \param Number Number to convert
 *  \return Pointer to ShortMessage with a % sign
 */
char *toText_percentage(int Number);

/** \brief Converts minutes to text
 *  \param Minute Number of minutes
 *  \return Pointer to ShortMessage with the "min" unit
 */
char *toText_minute(int Minute);

/** \brief Converts seconds to text
 *  \param Second Number of seconds
 *  \return Pointer to ShortMessage with the "sec" unit
 */
char *toText_second(int Second);

/** \brief Converts milliseconds to text
 *  \param MiliSecond Number of milliseconds
 *  \return Pointer to ShortMessage with the "ms" unit
 */
char *toText_milisecond(int MiliSecond);

/** \brief Converts a distance to text with a unit
 *  \param Distance Distance to convert
 *  \return Pointer to ShortMessage with cm or inch, depending on Metric
 */
char *toText_distance(float Distance);

/** \brief Converts total dissolved solids to text
 *  \param TDS Total dissolved solids in ppm
 *  \return Pointer to ShortMessage with the "ppm" unit
 */
char *toText_TDS(float TDS);

/** \} */

/** \name Status and state names
 *  The result is written into a separate label buffer, so it is safe to use it while building a text in ShortMessage.
 *  \{
 */

/** \brief Converts a boolean to an on/off label
 *  \param Status Boolean value to convert
 *  \return Pointer to the shared label buffer containing "ON" or "OFF"
 */
char *toText_onOff(bool Status);

/** \brief Converts an enabled state and switch state to a label
 *  \param Enabled Whether the component is enabled
 *  \param OnStatus Switch state used when Enabled is true
 *  \return Pointer to the shared label buffer containing "ON", "OFF" or "DISABLED"
 */
char *toText_onOffDisabled(bool Enabled, bool OnStatus);

/** \brief Converts a boolean to a yes/no label
 *  \param Status Boolean value to convert
 *  \return Pointer to the shared label buffer containing "YES" or "NO"
 */
char *toText_yesNo(bool Status);

/** \brief Converts a boolean to an enabled/disabled label
 *  \param Status Boolean value to convert
 *  \return Pointer to the shared label buffer containing "ENABLED" or "DISABLED"
 */
char *toText_enabledDisabled(bool Status);

/** \brief Converts a boolean to an online/offline label
 *  \param Status Boolean value to convert
 *  \return Pointer to the shared label buffer containing "ONLINE" or "OFFLINE"
 */
char *toText_onlineStatus(bool Status);

/** \brief Converts an Aeroponics tank state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_aeroTankState(AeroTankStates State);

/** \brief Converts an Aeroponics no-tank state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_aeroNoTankState(AeroNoTankStates State);

/** \brief Converts a waste reservoir state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_wasteReservoirStates(WasteReservoirStates State);

/** \brief Converts a water pump state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_waterPumpState(WaterPumpStates State);

/** \brief Converts a pressure pump state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_pressurePumpState(PressurePumpStates State);

/** \brief Converts a Hempy bucket state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing the state name or "?"
 */
char *toText_hempyState(HempyStates State);

/** \brief Converts a light state to text
 *  \param State State to convert
 *  \return Pointer to the shared label buffer containing a label such as "OFF", "ON" or "FADEIN", or "?"
 */
char *toText_lightState(LightStates State);

/** \} */

/** \name Text to values
 *  \{
 */

/** \brief Text to boolean
 *  \param Boolean Text to convert (case insensitive), can be nullptr
 *  \return true for "on", "1", "true" or "yes", false for anything else
 */
bool toBool(const char *Boolean);

/** \brief Text to int
 *  \param Integer Text to convert, can be nullptr (treated as 0)
 *  \return The converted integer, or 0 if Integer is nullptr
 */
int toInt(const char *Integer);

/** \brief Text to float
 *  \param Float Text to convert, can be nullptr (treated as 0.0)
 *  \return The converted floating-point number, or 0.0 if Float is nullptr
 */
float toFloat(const char *Float);

/** \brief Text to int, limited to Min..Max (safe to store in a smaller integer type)
 *  \param Integer Text to convert, can be nullptr (treated as 0)
 *  \param Min     Lowest value returned
 *  \param Max     Highest value returned
 *  \return The converted number, limited to Min..Max
 */
int toInt(const char *Integer, int Min, int Max);

/** \brief Text to float, limited to Min..Max
 *  \param Float Text to convert, can be nullptr (treated as 0.0)
 *  \param Min   Lowest value returned; also returned for NaN or values below Min
 *  \param Max   Highest value returned
 *  \return The converted number, limited to Min..Max
 */
float toFloat(const char *Float, float Min, float Max = 1.0e9f);

/** \} */

/** \brief Rounds to the nearest multiple of 10, a tie (5) rounds towards zero
 *  \param Number Number to round
 *  \return Rounded number, examples: 5 -> 0, 6 -> 10, -5 -> 0, -6 -> -10
 */
int roundToTenth(int Number);