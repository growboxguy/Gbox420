#include "Helpers.h"
 
int getFreeMemory()
{
  char top;
  extern int __heap_start, *__brkval;
  return (int)&top - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void appendField(const __FlashStringHelper *Key, const char *Value, const char *Suffix)
{
  size_t len = strlen(LongMessage);
  snprintf_P(LongMessage + len, LongMessageLength - len, PSTR(",\"%S%s\":\"%s\""), (PGM_P)Key, Suffix, Value);
}

void appendText(const char *Text)
{
  strlcat_P(LongMessage, PSTR(" "), LongMessageLength);
  strlcat(LongMessage, Text, LongMessageLength);
}
 
///< Conversions
 
float convertBetweenTempUnits(float Value)
{
  if (Metric)
    return round((Value - 32) * 55.555555) / 100.0;
  return round(Value * 180 + 3200.0) / 100.0;
}
 
float convertBetweenPressureUnits(float Value)
{
  if (Metric)
    return round(Value / 0.145038) / 100.0;
  return round(Value * 1450.38) / 100.0;
}
 
///< Text formatting
 
/** Copies a state name from Flash into its own buffer, leaving ShortMessage untouched */
static char *toLabel(const __FlashStringHelper *FlashText)
{
  static char Label[16];
  strlcpy_P(Label, (PGM_P)FlashText, sizeof(Label));
  return Label;
}
 
/** Writes a float with two decimals and a unit into ShortMessage */
static char *withUnit(float Number, const __FlashStringHelper *Unit)
{
  dtostrf(Number, 4, 2, ShortMessage);
  strcat_P(ShortMessage, (PGM_P)Unit);
  return ShortMessage;
}
 
/** Writes an integer and a unit into ShortMessage */
static char *withUnit(int Number, const __FlashStringHelper *Unit)
{
  itoa(Number, ShortMessage, 10);
  strcat_P(ShortMessage, (PGM_P)Unit);
  return ShortMessage;
}
 
char *toText(const __FlashStringHelper *FlashText)
{ ///< Not every external library supports __FlashStringHelper, this converts it to a RAM stored char *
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
 
char *toText(unsigned int Number)
{
  utoa(Number, ShortMessage, 10);
  return ShortMessage;
}
 
char *toText(float Number)
{
  if (isnan(Number))
    Number = -1.0;
  dtostrf(Number, 4, 2, ShortMessage); ///< Minimum 4 characters, 2 decimals
  return ShortMessage;
}
 
char *toText(double Number)
{
  return toText((float)Number);
}
 
char *toText_floatDecimals(float Number)
{
  if (isnan(Number))
    Number = -1.0;
  dtostrf(Number, 8, 6, ShortMessage); ///< Minimum 8 characters, 6 decimals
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
  dtostrf(isnan(Number2) ? -1.0 : Number2, 4, 2, Number2Char);
  toText(Number1);
  strlcat(ShortMessage, Separator, ShortMessageLength);
  strlcat(ShortMessage, Number2Char, ShortMessageLength);
  return ShortMessage;
}
 
char *toText_time(uint8_t Hour, uint8_t Minute)
{
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%02u:%02u"), Hour, Minute);
  return ShortMessage;
}
 
char *toText_temp(float Temp) { return withUnit(Temp, Metric ? F("°C") : F("°F")); }
char *toText_pressure(float Pressure) { return withUnit(Pressure, Metric ? F("bar") : F("psi")); }
char *toText_weight(float Weight) { return withUnit(Weight, Metric ? F("kg") : F("lbs")); }
char *toText_distance(float Distance) { return withUnit(Distance, Metric ? F("cm") : F("inch")); }
char *toText_TDS(float TDS) { return withUnit(TDS, F("ppm")); }
char *toText_percentage(float Number) { return withUnit(Number, F("%")); }
char *toText_percentage(int Number) { return withUnit(Number, F("%")); }
char *toText_minute(int Minute) { return withUnit(Minute, F("min")); }
char *toText_second(int Second) { return withUnit(Second, F("sec")); }
char *toText_milisecond(int MiliSecond) { return withUnit(MiliSecond, F("ms")); }
 
///< Status and state names
 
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
  case WaterPumpStates::DISABLED: return toLabel(F("DISABLED"));
  case WaterPumpStates::IDLE: return toLabel(F("IDLE"));
  case WaterPumpStates::RUNNING: return toLabel(F("RUNNING"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_wasteReservoirStates(WasteReservoirStates State)
{
  switch (State)
  {
  case WasteReservoirStates::FULL: return toLabel(F("FULL"));
  case WasteReservoirStates::IDLE: return toLabel(F("IDLE"));
  case WasteReservoirStates::RESERVED: return toLabel(F("RESERVED"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_pressurePumpState(PressurePumpStates State)
{
  switch (State)
  {
  case PressurePumpStates::DISABLED: return toLabel(F("DISABLED"));
  case PressurePumpStates::IDLE: return toLabel(F("IDLE"));
  case PressurePumpStates::PRIMING: return toLabel(F("PRIMING"));
  case PressurePumpStates::RUNNING: return toLabel(F("RUNNING"));
  case PressurePumpStates::BLOWOFF: return toLabel(F("BLOWOFF"));
  case PressurePumpStates::MIX: return toLabel(F("MIX"));
  case PressurePumpStates::BYPASSCLOSE: return toLabel(F("BYPASSCLOSE"));
  case PressurePumpStates::BYPASSOPEN: return toLabel(F("BYPASSOPEN"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_aeroTankState(AeroTankStates State)
{
  switch (State)
  {
  case AeroTankStates::DISABLED: return toLabel(F("DISABLED"));
  case AeroTankStates::IDLE: return toLabel(F("IDLE"));
  case AeroTankStates::SPRAY: return toLabel(F("SPRAY"));
  case AeroTankStates::STOPSPRAY: return toLabel(F("STOPSPRAY"));
  case AeroTankStates::RELEASE: return toLabel(F("RELEASE"));
  case AeroTankStates::REFILL: return toLabel(F("REFILL"));
  case AeroTankStates::DRAIN: return toLabel(F("DRAIN"));
  case AeroTankStates::MIX: return toLabel(F("MIX"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_aeroNoTankState(AeroNoTankStates State)
{
  switch (State)
  {
  case AeroNoTankStates::DISABLED: return toLabel(F("DISABLED"));
  case AeroNoTankStates::PRIMING: return toLabel(F("PRIMING"));
  case AeroNoTankStates::IDLE: return toLabel(F("IDLE"));
  case AeroNoTankStates::SPRAY: return toLabel(F("SPRAY"));
  case AeroNoTankStates::RELEASE: return toLabel(F("RELEASE"));
  case AeroNoTankStates::MIX: return toLabel(F("MIX"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_hempyState(HempyStates State)
{
  switch (State)
  {
  case HempyStates::DISABLED: return toLabel(F("DISABLED"));
  case HempyStates::IDLE: return toLabel(F("IDLE"));
  case HempyStates::WATERING: return toLabel(F("WATERING"));
  case HempyStates::DRAINING: return toLabel(F("DRAINING"));
  case HempyStates::DRY: return toLabel(F("DRY"));
  default: return toLabel(F("?"));
  }
}
 
char *toText_lightState(LightStates State)
{
  switch (State)
  {
  case LightStates::TURNEDOFF: return toLabel(F("OFF"));
  case LightStates::TURNEDON: return toLabel(F("ON"));
  case LightStates::FADEIN: return toLabel(F("FADEIN"));
  case LightStates::FADEOUT: return toLabel(F("FADEOUT"));
  case LightStates::DIMMED: return toLabel(F("DIMMED"));
  default: return toLabel(F("?"));
  }
}
 
///< Converting text to value
 
bool toBool(char *Boolean)
{
  return strcmp_P(Boolean, PSTR("on")) == 0 || strcmp_P(Boolean, PSTR("1")) == 0 ||
         strcmp_P(Boolean, PSTR("true")) == 0 || strcmp_P(Boolean, PSTR("yes")) == 0;
}
 
int toInt(char *Integer) { return atoi(Integer); }
 
float toFloat(char *Float) { return atof(Float); }
 
///< Rounding numbers
 
int roundToTenth(int Number)
{
  int SmallerMultiple = (Number / 10) * 10;
  int LargerMultiple = SmallerMultiple + 10;
  return (Number - SmallerMultiple > LargerMultiple - Number) ? LargerMultiple : SmallerMultiple;
}
 