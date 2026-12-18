/*! \file
 *  \brief     Set of common functions any class can use
 *  \details   Number conversions are written into the ShortMessage global char array.
 *             Status and state names (ON/OFF, IDLE..) use a separate label buffer, so they can be printed into ShortMessage.
 *  \attention Every function returns a pointer to a shared buffer: the result is overwritten by the next call
 *             of the same kind. Do not use two results of the same kind in one snprintf() call.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */

#pragma once

#include <Arduino.h>
#include <TimeLib.h> // Keeping track of time
#include <avr/wdt.h> // Watchdog timer
#include "../SerialLog.h"
#include "../Settings.h" // Storing/reading defaults

///< State machine - Defining possible states

enum class WasteReservoirStates : uint8_t { FULL, IDLE, RESERVED };
enum class WaterPumpStates : uint8_t { DISABLED, IDLE, RUNNING };
enum class HempyStates : uint8_t { DISABLED, IDLE, WATERING, DRAINING, DRY };
enum class PressurePumpStates : uint8_t { DISABLED, IDLE, PRIMING, RUNNING, BLOWOFF, MIX, BYPASSCLOSE, BYPASSOPEN };
enum class AeroTankStates : uint8_t { DISABLED, IDLE, SPRAY, STOPSPRAY, RELEASE, REFILL, DRAIN, MIX };
enum class AeroNoTankStates : uint8_t { DISABLED, IDLE, PRIMING, SPRAY, RELEASE, MIX };
enum class LightStates : uint8_t { TURNEDOFF, TURNEDON, FADEIN, FADEOUT, DIMMED }; ///< Light controller with PWM dimming

extern Settings *ModuleSettings;
extern bool &Debug;
extern bool &Metric;

int getFreeMemory();
float convertBetweenTempUnits(float Value);
float convertBetweenPressureUnits(float Value);
float convertBetweenWeightUnits(float Value);
float weightLimit();      ///< Upper limit of the weight settings in the current unit (kg / lbs)
float smallWeightLimit(); ///< Upper limit of the watering increment, evaporation and drain targets in the current unit (kg / lbs)
float pressureLimit();    ///< Upper limit of the pressure settings in the current unit (bar / psi)
void appendField(const __FlashStringHelper *Key, const char *Value, const char *Suffix = "");
void appendText(const char *Text);
void appendFormat_P(PGM_P Format, ...); ///< printf style append to LongMessage, the format string has to be stored in flash: PSTR("..")
bool parseTime(const char *Text, uint8_t &Hour, uint8_t &Minute);
bool parseTimeCommand(const char *Text, int Values[6]);

///< Numbers to text - result is in ShortMessage
char *toText(const __FlashStringHelper *FlashText);
char *toText(int Number);
char *toText(long Number);
char *toText(unsigned long Number);
char *toText(unsigned int Number);
char *toText(float Number);
char *toText(double Number);
char *toText(int Number1, const char *Separator, int Number2);
char *toText(float Number1, const char *Separator, float Number2);
char *toText_floatDecimals(float Number);
char *toText_time(uint8_t Hour, uint8_t Minute);
char *toText_temp(float Temp);
char *toText_pressure(float Pressure);
char *toText_weight(float Weight);
char *toText_percentage(float Number);
char *toText_percentage(int Number);
char *toText_minute(int Minute);
char *toText_second(int Second);
char *toText_milisecond(int MiliSecond);
char *toText_distance(float Distance);
char *toText_TDS(float TDS);

///< Status and state names - result is in the label buffer
char *toText_onOff(bool Status);
char *toText_onOffDisabled(bool Enabled, bool OnStatus);
char *toText_yesNo(bool Status);
char *toText_enabledDisabled(bool Status);
char *toText_onlineStatus(bool Status);
char *toText_aeroTankState(AeroTankStates State);
char *toText_aeroNoTankState(AeroNoTankStates State);
char *toText_wasteReservoirStates(WasteReservoirStates State);
char *toText_waterPumpState(WaterPumpStates State);
char *toText_pressurePumpState(PressurePumpStates State);
char *toText_hempyState(HempyStates State);
char *toText_lightState(LightStates State);

///< Text to values
bool toBool(const char *Boolean);
int toInt(const char *Integer);
float toFloat(const char *Float);
int toInt(const char *Integer, int Min, int Max);                ///< Text to int, limited to Min..Max (safe to store in a smaller integer type)
float toFloat(const char *Float, float Min, float Max = 1.0e9f); ///< Text to float, limited to Min..Max
int roundToTenth(int Number);
