#include "LightSensor.h"
#include "Sound.h"

LightSensor::LightSensor(const __FlashStringHelper *Name, Module *Parent, Settings::LightSensorSettings *DefaultSettings, Lights *LightSource)
    : Common(Name),
      Parent(Parent),
      LightSource(LightSource),
      DigitalPin(DefaultSettings->DigitalPin),
      AnalogPin(DefaultSettings->AnalogPin)
{
  pinMode(DigitalPin, INPUT);
  pinMode(AnalogPin, INPUT);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
}

void LightSensor::refresh_FiveSec()
{
  if (CalibrateRequested)
    calibrate();
  Dark = digitalRead(DigitalPin);
  LightReading = readLight();
}

void LightSensor::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"R\":\"%d\",\"D\":\"%d\"}}"), (PGM_P)Name, LightReading, Dark);
  logToSerials(LongMessage, true, 0);
}

///< Calibration

void LightSensor::triggerCalibration()
{
  CalibrateRequested = true;
  logToSerials(getName(F("calibrating")), true, 1);
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnSound();
}

void LightSensor::calibrate()
{
  CalibrateRequested = false;
  if (LightSource == nullptr) // No light source to measure
    return;
  if (LightSource->getDimmed()) // Calibrating would end the temporary dimming
  {
    logToSerials(getName(F("calibration skipped, lights are dimmed")), true, 1);
    return;
  }
  bool LastStatus = LightSource->getStatus();
  LightSource->setLightOnOff(false, false, true); // Reading in darkness (true = silent, no beeps)
  wdt_reset();
  delay(CalibrationDelayMs);
  Readings[0] = readLight();
  LightSource->setLightOnOff(true, false, true);
  for (uint8_t i = 1; i < ReadingCount; i++) // 0%, 10% .. 100%
  {
    LightSource->setBrightness((i - 1) * 10, false, false); // Not stored, the saved brightness is untouched
    wdt_reset();
    delay(CalibrationDelayMs);
    Readings[i] = readLight();
  }
  LightSource->setLightOnOff(LastStatus, false, true); // Also re-applies the saved brightness
  logToSerials(getName(F("calibrated")), true, 1);
  getCalibrationReadings();
  logToSerials(LongMessage, true, 0);
}

void LightSensor::getCalibrationReadings()
{
  int Position = snprintf_P(LongMessage, LongMessageLength, PSTR("{\"Readings\":["));
  for (uint8_t i = 0; i < ReadingCount && Position < (int)LongMessageLength; i++)
  {
    Position += snprintf_P(LongMessage + Position, LongMessageLength - Position,
                           PSTR("%d%s"), Readings[i], (i < ReadingCount - 1) ? "," : "]}");
  }
}

///< Readings

int LightSensor::readLight() { return 1023 - analogRead(AnalogPin); }
int LightSensor::getReading() { return LightReading; }
bool LightSensor::getDark() { return Dark; }
char *LightSensor::getDarkText(bool UseWords) { return UseWords ? toText_yesNo(Dark) : toText(Dark); }
char *LightSensor::getReadingText() { return toText(LightReading); }
