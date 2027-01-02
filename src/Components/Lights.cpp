/*! \file
 *  \brief     Implementation of the Lights class, documented in Lights.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Lights.h"
#include "Sound.h"

Lights::Lights(const __FlashStringHelper *Name, Module *Parent, Settings::LightsSettings *DefaultSettings)
    : Common(Name),
      OnHour(DefaultSettings->OnHour),
      OnMinute(DefaultSettings->OnMinute),
      OffHour(DefaultSettings->OffHour),
      OffMinute(DefaultSettings->OffMinute),
      Brightness(DefaultSettings->Brightness),
      Parent(Parent),
      RelayPin(DefaultSettings->RelayPin),
      DimmingPin(DefaultSettings->DimmingPin),
      DimmingLimit(DefaultSettings->DimmingLimit),
      DimmingDuration(DefaultSettings->DimmingDuration),
      DimmingLevel(DefaultSettings->DimmingLevel),
      Status(DefaultSettings->Status),
      TimerEnabled(DefaultSettings->TimerEnabled)
{
  digitalWrite(RelayPin, HIGH); // Relay off before enabling the output
  pinMode(RelayPin, OUTPUT);
  pinMode(DimmingPin, OUTPUT);
  setBrightness(Brightness, false, false);
  updateRelay();
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
}

void Lights::refresh_Sec()
{
  if (Dimmed && millis() - DimmingTimer >= DimmingDuration * 60000UL)
    dimLightsOnOff();
  checkTimer();
  updateRelay();
}

void Lights::report()
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"S\":\"%d\",\"CB\":\"%d\",\"B\":\"%d\",\"T\":\"%d\",\"On\":\"%02d:%02d\",\"Of\":\"%02d:%02d\",\"DD\":\"%d\",\"DL\":\"%d\"}}"),
             (PGM_P)Name, Status, Status ? Brightness : 0, Brightness, TimerEnabled,
             OnHour, OnMinute, OffHour, OffMinute, DimmingDuration, DimmingLevel);
  logToSerials(LongMessage, true, 0);
}

// Switching and dimming

void Lights::setLightOnOff(bool NewStatus, bool LogThis, bool Silent)
{
  Status = NewStatus;
  Dimmed = false;
  setBrightness(Brightness, false, false);
  updateRelay();
  if (LogThis)
    logToSerials(getName(toText_onOff(Status)), true, 1);
  if (!Silent)
    playSound(Status);
}

void Lights::setBrightness(int NewBrightness, bool LogThis, bool StoreSetting)
{
  NewBrightness = constrain(NewBrightness, 0, 100); // int: a uint8_t would wrap 256 to 0 before the limit
  if (StoreSetting)
  {
    Brightness = NewBrightness;
    if (Dimmed) // A new brightness ends the temporary dimming
    {
      Dimmed = false;
      updateRelay(); // Dimming kept the relay on even if Status is OFF
    }
  }
  // The optocoupler inverts the signal: 0% brightness = highest duty cycle, limited by DimmingLimit
  int MaxDuty = 255 * (100 - DimmingLimit) / 100;
  analogWrite(DimmingPin, map(NewBrightness, 0, 100, MaxDuty, 0));

  if (LogThis)
    logToSerials(getName(F("brightness updated")), true, 1);
}

void Lights::dimLightsOnOff()
{
  Dimmed = !Dimmed;
  if (Dimmed)
    DimmingTimer = millis();
  setBrightness(Dimmed ? DimmingLevel : Brightness, false, false);
  updateRelay();
  logToSerials(getName(Dimmed ? F("dimming ON") : F("dimming OFF")), true, 1);
  playSound(Dimmed);
}

void Lights::setDimDuration(int NewDuration)
{
  DimmingDuration = constrain(NewDuration, 1, 255); // 0 would end the dimming immediately, the setting is a uint8_t
  logToSerials(getName(F("dimming updated")), true, 1);
}

void Lights::setDimLevel(int NewLevel)
{
  DimmingLevel = constrain(NewLevel, 0, 100);
  if (Dimmed) // Apply the new level right away while dimming
    setBrightness(DimmingLevel, false, false);
  logToSerials(getName(F("dimming updated")), true, 1);
}

void Lights::updateRelay()
{
  digitalWrite(RelayPin, (Status || Dimmed) ? LOW : HIGH);
}

// Timer

void Lights::checkTimer()
{
  if (!TimerEnabled)
    return;

  time_t Now = now();
  int On = OnHour * 100 + OnMinute; // Example: 8:10 = 810
  int Off = OffHour * 100 + OffMinute;
  int Current = hour(Now) * 100 + minute(Now);
  bool ShouldBeOn;
  if (On == Off)
  {
    ShouldBeOn = true; // On == Off means the timer window is zero-length: keep the light on (24/7)
  }
  else
  {
    ShouldBeOn = (On < Off) ? (On <= Current && Current < Off) // Same day
                            : (On <= Current || Current < Off); // Over midnight
  }
  if (ShouldBeOn != Status)
    setLightOnOff(ShouldBeOn, false);
}

void Lights::setTimerOnOff(bool TimerState)
{
  TimerEnabled = TimerState;
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("%s %s"),
             getName(F("timer")),
             toText_enabledDisabled(TimerEnabled));
  logToSerials(LongMessage, true, 1);
  playSound(TimerEnabled);
  checkTimer();
}

void Lights::setOnTime(const char *OnTime)
{
  uint8_t Hour, Minute;
  if (parseTime(OnTime, Hour, Minute))
  {
    setOnHour(Hour);
    setOnMinute(Minute);
  }
}

void Lights::setOffTime(const char *OffTime)
{
  uint8_t Hour, Minute;
  if (parseTime(OffTime, Hour, Minute))
  {
    setOffHour(Hour);
    setOffMinute(Minute);
  }
}

void Lights::setOnHour(int NewHour)
{
  OnHour = constrain(NewHour, 0, 23);
}

void Lights::setOnMinute(int NewMinute)
{
  OnMinute = constrain(NewMinute, 0, 59);
  logToSerials(getName(F("ON time updated")), true, 1);
  playSound(true);
}

void Lights::setOffHour(int NewHour)
{
  OffHour = constrain(NewHour, 0, 23);
}

void Lights::setOffMinute(int NewMinute)
{
  OffMinute = constrain(NewMinute, 0, 59);
  logToSerials(getName(F("OFF time updated")), true, 1);
  playSound(true);
}

// Getters

bool Lights::getStatus() { return Status; }
int Lights::getBrightness() { return Brightness; }
char *Lights::getStatusText() { return toText(Status); }
char *Lights::getTimerOnOffText() { return toText(TimerEnabled); }
char *Lights::getOnTimeText() { return toText_time(OnHour, OnMinute); }
char *Lights::getOffTimeText() { return toText_time(OffHour, OffMinute); }
char *Lights::getBrightnessText() { return toText(Brightness); }
char *Lights::getCurrentBrightnessText() { return toText(Status ? Brightness : 0); }
bool Lights::getDimmed() { return Dimmed; }

char *Lights::getStateText()
{
  return toText_lightState(Dimmed ? LightStates::DIMMED : Status ? LightStates::TURNEDON
                                                                 : LightStates::TURNEDOFF);
}

// Helpers

void Lights::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}