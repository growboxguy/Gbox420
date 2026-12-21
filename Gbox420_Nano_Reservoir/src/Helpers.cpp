/*! \file
 *  \brief     Implementation of the common helper functions declared in Helpers.h
 *  \details   The public functions are documented in Helpers.h, this file documents the file-local helpers and the implementation details.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "Helpers.h"
#include <stdarg.h>

int getFreeMemory()
{
  char top;
  extern int __heap_start, *__brkval;
  return (int)&top - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void appendField(const __FlashStringHelper *Key, const char *Value, const char *Suffix)
{
  size_t len = strlen(LongMessage);
  if (len + 1 >= LongMessageLength) // Buffer already full, (LongMessageLength - len) would be 0 or underflow
    return;
  snprintf_P(LongMessage + len, LongMessageLength - len, PSTR(",\"%S%s\":\"%s\""), (PGM_P)Key, Suffix, Value);
}

void appendText(const char *Text)
{
  strlcat_P(LongMessage, PSTR(" "), LongMessageLength);
  strlcat(LongMessage, Text, LongMessageLength);
}

/** Uses the remaining buffer size so the output is truncated instead of overflowing */
void appendFormat_P(PGM_P Format, ...)
{
  size_t len = strlen(LongMessage);
  if (len + 1 >= LongMessageLength) // Buffer already full
    return;
  va_list Arguments;
  va_start(Arguments, Format);
  vsnprintf_P(LongMessage + len, LongMessageLength - len, Format, Arguments);
  va_end(Arguments);
}

// Conversions

float convertBetweenTempUnits(float Value)
{
  if (Metric)
    return round((Value - 32.0f) * 55.555555f) / 100.0f; // °F to °C, 2 decimals
  return round(Value * 180.0f + 3200.0f) / 100.0f;       // °C to °F, 2 decimals
}

float convertBetweenPressureUnits(float Value)
{
  if (Metric)
    return round(Value / 0.145038f) / 100.0f; // psi to bar, 2 decimals
  return round(Value * 1450.38f) / 100.0f;    // bar to psi, 2 decimals
}

float convertBetweenWeightUnits(float Value)
{
  if (Metric)
    return round(Value * 45.3592f) / 100.0f; // lbs to kg, 2 decimals
  return round(Value * 220.462f) / 100.0f;   // kg to lbs, 2 decimals
}

// Text formatting

/** \brief Copies a state name from Flash into its own buffer, leaving ShortMessage untouched
 *  \param FlashText Text stored in flash: F("..")
 *  \return Pointer to a static 16 byte label buffer, overwritten by the next call. Longest label: BYPASSCLOSE (11 characters)
 */
static char *toLabel(const __FlashStringHelper *FlashText)
{
  static char Label[16]; // Longest label: BYPASSCLOSE (11 characters)
  strlcpy_P(Label, (PGM_P)FlashText, sizeof(Label));
  return Label;
}

/** \brief Writes a float with two decimals and a unit into ShortMessage
 *  \param Number Number to write, an invalid (NaN) number is reported as -1.00
 *  \param Unit   Unit appended after the number, stored in flash: F("..")
 *  \return Pointer to ShortMessage
 */
static char *withUnit(float Number, const __FlashStringHelper *Unit)
{
  if (isnan(Number))
    Number = -1.0f; // Same as toText(float): an invalid reading is reported as -1.00 instead of "nan"
  dtostrf(Number, 4, 2, ShortMessage);
  strlcat_P(ShortMessage, (PGM_P)Unit, ShortMessageLength);
  return ShortMessage;
}

/** \brief Writes an integer and a unit into ShortMessage
 *  \param Number Number to write
 *  \param Unit   Unit appended after the number, stored in flash: F("..")
 *  \return Pointer to ShortMessage
 */
static char *withUnit(int Number, const __FlashStringHelper *Unit)
{
  itoa(Number, ShortMessage, 10);
  strlcat_P(ShortMessage, (PGM_P)Unit, ShortMessageLength);
  return ShortMessage;
}

char *toText(const __FlashStringHelper *FlashText)
{ // Not every external library supports __FlashStringHelper, this converts it to a RAM stored char *
  strlcpy_P(ShortMessage, (PGM_P)FlashText, ShortMessageLength);
  return ShortMessage;
}

char *toText(int Number)
{
  itoa(Number, ShortMessage, 10);
  return ShortMessage;
}

char *toText(long Number)
{
  ltoa(Number, ShortMessage, 10);
  return ShortMessage;
}

char *toText(unsigned long Number)
{
  ultoa(Number, ShortMessage, 10);
  return ShortMessage;
}

char *toText(unsigned int Number)
{
  utoa(Number, ShortMessage, 10);
  return ShortMessage;
}

char *toText(float Number)
{
  if (isnan(Number))
    Number = -1.0f;
  dtostrf(Number, 4, 2, ShortMessage); // Minimum 4 characters, 2 decimals
  return ShortMessage;
}

char *toText(double Number)
{
  return toText((float)Number);
}

char *toText_floatDecimals(float Number)
{
  if (isnan(Number))
    Number = -1.0f;
  dtostrf(Number, 8, 6, ShortMessage); // Minimum 8 characters, 6 decimals
  return ShortMessage;
}

char *toText(int Number1, const char *Separator, int Number2)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%d%s%d"), Number1, Separator, Number2);
  return ShortMessage;
}

char *toText(float Number1, const char *Separator, float Number2)
{
  char Number2Char[WordLength];
  dtostrf(isnan(Number2) ? -1.0f : Number2, 4, 2, Number2Char);
  toText(Number1);
  strlcat(ShortMessage, Separator, ShortMessageLength);
  strlcat(ShortMessage, Number2Char, ShortMessageLength);
  return ShortMessage;
}

bool parseTime(const char *Text, uint8_t &Hour, uint8_t &Minute)
{
  if (Text == nullptr || strlen(Text) != 4)
    return false;
  for (uint8_t i = 0; i < 4; i++)
  {
    if (Text[i] < '0' || Text[i] > '9')
      return false;
  }
  uint8_t ParsedHour = (Text[0] - '0') * 10 + (Text[1] - '0');
  uint8_t ParsedMinute = (Text[2] - '0') * 10 + (Text[3] - '0');
  if (ParsedHour > 23 || ParsedMinute > 59)
    return false;
  Hour = ParsedHour;
  Minute = ParsedMinute;
  return true;
}

// Parses "TIME:<n>:<n>:<n>:<n>:<n>:<n>" into six integers.
// Returns true on success, false if the format is wrong. Trailing text is ignored.
bool parseTimeCommand(const char *commandText, int parsedNumbers[6])
{
  const uint8_t NumberCount = 6;
  // Must start with "TIME:" (compared against flash-stored string)
  if (commandText == nullptr || strncmp_P(commandText, PSTR("TIME:"), 5) != 0)
    return false;
  const char *cursor = commandText + 5; // Move past "TIME:"
  for (uint8_t numberIndex = 0; numberIndex < NumberCount; numberIndex++)
  {
    // Every field must start with at least one digit
    if (*cursor < '0' || *cursor > '9')
      return false;
    int number = 0;
    while (*cursor >= '0' && *cursor <= '9')
    {
      if (number > 999) // Too many digits
        return false;
      number = number * 10 + (*cursor - '0');
      cursor++;
    }
    parsedNumbers[numberIndex] = number;
    // Numbers must be separated by ':' (none needed after the last one)
    if (numberIndex < NumberCount - 1)
    {
      if (*cursor != ':')
        return false;
      cursor++;
    }
  }
  return true;
}

char *toText_time(uint8_t Hour, uint8_t Minute)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%02u:%02u"), (unsigned int)Hour, (unsigned int)Minute);
  return ShortMessage;
}

char *toText_temp(float Temp) { return withUnit(Temp, Metric ? F("C") : F("F")); }
char *toText_pressure(float Pressure) { return withUnit(Pressure, Metric ? F("bar") : F("psi")); }
char *toText_weight(float Weight) { return withUnit(Weight, Metric ? F("kg") : F("lbs")); }
char *toText_distance(float Distance) { return withUnit(Distance, Metric ? F("cm") : F("inch")); }
char *toText_TDS(float TDS) { return withUnit(TDS, F("ppm")); }
char *toText_percentage(float Number) { return withUnit(Number, F("%")); }
char *toText_percentage(int Number) { return withUnit(Number, F("%")); }
char *toText_minute(int Minute) { return withUnit(Minute, F("min")); }
char *toText_second(int Second) { return withUnit(Second, F("sec")); }
char *toText_milisecond(int MiliSecond) { return withUnit(MiliSecond, F("ms")); }

// Status and state names

char *toText_yesNo(bool Status) { return toLabel(Status ? F("YES") : F("NO")); }
char *toText_enabledDisabled(bool Status) { return toLabel(Status ? F("ENABLED") : F("DISABLED")); }
char *toText_onOff(bool Status) { return toLabel(Status ? F("ON") : F("OFF")); }
char *toText_onlineStatus(bool Status) { return toLabel(Status ? F("ONLINE") : F("OFFLINE")); }

char *toText_onOffDisabled(bool Enabled, bool OnStatus)
{
  return Enabled ? toText_onOff(OnStatus) : toLabel(F("DISABLED"));
}

char *toText_waterPumpState(WaterPumpStates State)
{
  switch (State)
  {
  case WaterPumpStates::DISABLED:
    return toLabel(F("DISABLED"));
  case WaterPumpStates::IDLE:
    return toLabel(F("IDLE"));
  case WaterPumpStates::RUNNING:
    return toLabel(F("RUNNING"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_wasteReservoirStates(WasteReservoirStates State)
{
  switch (State)
  {
  case WasteReservoirStates::FULL:
    return toLabel(F("FULL"));
  case WasteReservoirStates::IDLE:
    return toLabel(F("IDLE"));
  case WasteReservoirStates::RESERVED:
    return toLabel(F("RESERVED"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_pressurePumpState(PressurePumpStates State)
{
  switch (State)
  {
  case PressurePumpStates::DISABLED:
    return toLabel(F("DISABLED"));
  case PressurePumpStates::IDLE:
    return toLabel(F("IDLE"));
  case PressurePumpStates::PRIMING:
    return toLabel(F("PRIMING"));
  case PressurePumpStates::RUNNING:
    return toLabel(F("RUNNING"));
  case PressurePumpStates::BLOWOFF:
    return toLabel(F("BLOWOFF"));
  case PressurePumpStates::MIX:
    return toLabel(F("MIX"));
  case PressurePumpStates::BYPASSCLOSE:
    return toLabel(F("BYPASSCLOSE"));
  case PressurePumpStates::BYPASSOPEN:
    return toLabel(F("BYPASSOPEN"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_aeroTankState(AeroTankStates State)
{
  switch (State)
  {
  case AeroTankStates::DISABLED:
    return toLabel(F("DISABLED"));
  case AeroTankStates::IDLE:
    return toLabel(F("IDLE"));
  case AeroTankStates::SPRAY:
    return toLabel(F("SPRAY"));
  case AeroTankStates::STOPSPRAY:
    return toLabel(F("STOPSPRAY"));
  case AeroTankStates::RELEASE:
    return toLabel(F("RELEASE"));
  case AeroTankStates::REFILL:
    return toLabel(F("REFILL"));
  case AeroTankStates::DRAIN:
    return toLabel(F("DRAIN"));
  case AeroTankStates::MIX:
    return toLabel(F("MIX"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_aeroNoTankState(AeroNoTankStates State)
{
  switch (State)
  {
  case AeroNoTankStates::DISABLED:
    return toLabel(F("DISABLED"));
  case AeroNoTankStates::PRIMING:
    return toLabel(F("PRIMING"));
  case AeroNoTankStates::IDLE:
    return toLabel(F("IDLE"));
  case AeroNoTankStates::SPRAY:
    return toLabel(F("SPRAY"));
  case AeroNoTankStates::RELEASE:
    return toLabel(F("RELEASE"));
  case AeroNoTankStates::MIX:
    return toLabel(F("MIX"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_hempyState(HempyStates State)
{
  switch (State)
  {
  case HempyStates::DISABLED:
    return toLabel(F("DISABLED"));
  case HempyStates::IDLE:
    return toLabel(F("IDLE"));
  case HempyStates::WATERING:
    return toLabel(F("WATERING"));
  case HempyStates::DRAINING:
    return toLabel(F("DRAINING"));
  case HempyStates::DRY:
    return toLabel(F("DRY"));
  default:
    return toLabel(F("?"));
  }
}

char *toText_lightState(LightStates State)
{
  switch (State)
  {
  case LightStates::TURNEDOFF:
    return toLabel(F("OFF"));
  case LightStates::TURNEDON:
    return toLabel(F("ON"));
  case LightStates::FADEIN:
    return toLabel(F("FADEIN"));
  case LightStates::FADEOUT:
    return toLabel(F("FADEOUT"));
  case LightStates::DIMMED:
    return toLabel(F("DIMMED"));
  default:
    return toLabel(F("?"));
  }
}

// Converting text to value

bool toBool(const char *Boolean)
{
  if (Boolean == nullptr)
    return false;
  return strcasecmp_P(Boolean, PSTR("on")) == 0 || strcasecmp_P(Boolean, PSTR("1")) == 0 ||
         strcasecmp_P(Boolean, PSTR("true")) == 0 || strcasecmp_P(Boolean, PSTR("yes")) == 0;
}

int toInt(const char *Integer) { return Integer == nullptr ? 0 : atoi(Integer); }

float toFloat(const char *Float) { return Float == nullptr ? 0.0f : atof(Float); }

int toInt(const char *Integer, int Min, int Max)
{
  long Value = (Integer == nullptr) ? 0 : atol(Integer); // long: atoi() would wrap values above 32767
  if (Value < Min)
    return Min;
  if (Value > Max)
    return Max;
  return (int)Value;
}

float toFloat(const char *Float, float Min, float Max)
{
  float Value = toFloat(Float);
  if (isnan(Value) || Value < Min)
    return Min;
  if (Value > Max)
    return Max;
  return Value;
}

// Rounding numbers

int roundToTenth(int Number)
{
  if (Number < 0)
    return -roundToTenth(-Number);
  return ((Number + 4) / 10) * 10;
}