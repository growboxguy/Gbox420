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
      Status(DefaultSettings->Status),
      TimerEnabled(DefaultSettings->TimerEnabled)
{
  digitalWrite(RelayPin, HIGH); // Relay off before enabling the output
  pinMode(RelayPin, OUTPUT);
  pinMode(DimmingPin, OUTPUT);
  setBrightness(Brightness, false, false);
  checkTimer();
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

/**
 * @brief Report current state in a JSON format to the serial output
 */
void Lights::report()
  
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"S\":\"%d\",\"CB\":\"%d\",\"B\":\"%d\",\"T\":\"%d\",\"On\":\"%02u:%02u\",\"Of\":\"%02u:%02u\"}}"),
             (PGM_P)Name, Status, Status ? Brightness : 0, Brightness, TimerEnabled,
             OnHour, OnMinute, OffHour, OffMinute);
  logToSerials(LongMessage, true, 0);
}

///< Switching and dimming

void Lights::setLightOnOff(bool NewStatus, bool LogThis)
{
  Status = NewStatus;
  Dimmed = false; // Switching ends the temporary dimming
  setBrightness(Brightness, false, false);
  updateRelay();
  if (LogThis)
    logToSerials(getName(toText_onOff(Status)), true, 1);
  playSound(Status);
}

void Lights::setBrightness(uint8_t NewBrightness, bool LogThis, bool StoreSetting)
{
  NewBrightness = min(NewBrightness, (uint8_t)100);
  if (StoreSetting)
    Brightness = NewBrightness;

  // The optocoupler inverts the signal: 0% brightness = highest duty cycle, limited by DimmingLimit
  int MaxDuty = 255 * (100 - DimmingLimit) / 100;
  analogWrite(DimmingPin, map(NewBrightness, 0, 100, MaxDuty, 0));

  if (LogThis)
  {
    logToSerials(getName(F("brightness updated")), true, 1);
  }
}

void Lights::dimLightsOnOff()
{
  Dimmed = !Dimmed;
  if (Dimmed)
    DimmingTimer = millis();
  setBrightness(Dimmed ? 1 : Brightness, false, false);
  updateRelay();
  logToSerials(getName(Dimmed ? F("dimming ON") : F("dimming OFF")), true, 1);
  playSound(Dimmed);
}

void Lights::setDimDuration(int NewDuration)
{
  DimmingDuration = NewDuration;
  logToSerials(getName(F("dimming updated")), true, 1);
}

void Lights::updateRelay()
{
  digitalWrite(RelayPin, (Status || Dimmed) ? LOW : HIGH);
}

///< Timer

void Lights::checkTimer()
{
  if (!TimerEnabled)
    return;

  time_t Now = now();
  int On = OnHour * 100 + OnMinute; // Example: 8:10 = 810
  int Off = OffHour * 100 + OffMinute;
  int Current = hour(Now) * 100 + minute(Now);
  bool ShouldBeOn = (On <= Off) ? (On <= Current && Current < Off)  // Same day
                                : (On <= Current || Current < Off); // Over midnight
  if (ShouldBeOn != Status)
    setLightOnOff(ShouldBeOn, false);
}

void Lights::setTimerOnOff(bool TimerState)
{
  TimerEnabled = TimerState;
  snprintf(LongMessage, sizeof(LongMessage),
         "{\"%s %s\"}",
         getName(F("timer"), true),
         toText_enabledDisabled(TimerEnabled));
  logToSerials(LongMessage, true, 1);
  playSound(TimerEnabled);
  checkTimer();
}

void Lights::setOnTime(char *OnTime)
{
  if (strlen(OnTime) != 4)
    return;
  int Value = atoi(OnTime); // hhmm
  setOnHour(Value / 100);
  setOnMinute(Value % 100);
}

void Lights::setOffTime(char *OffTime)
{
  if (strlen(OffTime) != 4)
    return;
  int Value = atoi(OffTime);
  setOffHour(Value / 100);
  setOffMinute(Value % 100);
}

void Lights::setOnHour(uint8_t NewHour)
{
  OnHour = NewHour;
}

void Lights::setOnMinute(uint8_t NewMinute)
{
  OnMinute = NewMinute;
  logToSerials(getName(F("ON time updated")), true, 1);
  playSound(true);
}

void Lights::setOffHour(uint8_t NewHour)
{
  OffHour = NewHour;
}

void Lights::setOffMinute(uint8_t NewMinute)
{
  OffMinute = NewMinute;
  logToSerials(getName(F("OFF time updated")), true, 1);
  playSound(true);
}

///< Getters

bool Lights::getStatus() { return Status; }
int Lights::getBrightness() { return Brightness; }
char *Lights::getTimerOnOffText() { return toText(TimerEnabled); }
char *Lights::getOnTimeText() { return toText_time(OnHour, OnMinute); }
char *Lights::getOffTimeText() { return toText_time(OffHour, OffMinute); }

char *Lights::getStateText()
{
  return toText_lightState(Dimmed ? LightStates::DIMMED : Status ? LightStates::TURNEDON
                                                                 : LightStates::TURNEDOFF);
}

char *Lights::getBrightnessText()
{
  itoa(Brightness, ShortMessage, 10);
  return ShortMessage;
}

char *Lights::getCurrentBrightnessText()
{
  itoa(Status ? Brightness : 0, ShortMessage, 10);
  return ShortMessage;
}

///< Helpers

void Lights::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}
