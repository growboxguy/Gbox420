/*! \file
 *  \brief     Implementation of the Aeroponics class, documented in Aeroponics.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "Aeroponics.h"

// TODO: Spray solenoid timeout, SprayTimer review

Aeroponics::Aeroponics(const __FlashStringHelper *Name,
                       Module *Parent,
                       Settings::AeroponicsSettings *DefaultSettings,
                       PressurePump *Pump,
                       PressureSensor *FeedbackPressureSensor)

    : Common(Name), // initialize Common class (base class)
      Pump(Pump),
      FeedbackPressureSensor(FeedbackPressureSensor),
      Parent(Parent),
      SpraySolenoidClosingDelay(DefaultSettings->SpraySolenoidClosingDelay),
      SprayEnabled(DefaultSettings->SprayEnabled),
      Duration(DefaultSettings->Duration),
      DayInterval(DefaultSettings->DayInterval),
      NightInterval(DefaultSettings->NightInterval),
      MinPressure(DefaultSettings->MinPressure),
      MaxPressure(DefaultSettings->MaxPressure)
{
  logToSerials(F(""), true, 0);  // New line
  logToSerials(F(""), false, 1); // Extra indentation
  SpraySwitch = new Switch(F("SpraySolenoid"), DefaultSettings->SpraySolenoidPin, DefaultSettings->SpraySolenoidNegativeLogic);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  logToSerials(F("Aeroponics ready"), true, 3);
  if (SprayEnabled)
  {
    State = AeroTankStates::IDLE;
    sprayNow(false); // Safety feature: Start with a spray after a reset if enabled
  }
  else
  {
    State = AeroTankStates::DISABLED;
  }
}

void Aeroponics::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, getStateText());
  appendField(F("LS"), getLastSprayPressureText());
  appendField(F("Mn"), getMinPressureText());
  appendField(F("Mx"), getMaxPressureText());
  appendField(F("SE"), getSprayEnabledText());
  appendField(F("DM"), getDayModeText());
  appendField(F("D"), getDurationText());
  appendField(F("DI"), getDayIntervalText());
  appendField(F("NI"), getNightIntervalText());
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

void Aeroponics::refresh_Sec()
{
  updateState(State);
}

void Aeroponics::processTimeCriticalStuff() // Called every 0.1sec
{
  if (State == AeroTankStates::SPRAY || State == AeroTankStates::STOPSPRAY)
    updateState(State);
}

void Aeroponics::updateState(AeroTankStates NewState) // When the current State is passed it only refreshes it
{
  bool BlockOverWritingState = false; // Used when a state transitions to a new state
  if (State != NewState)
  {
    strlcpy_P(LongMessage, (PGM_P)Name, LongMessageLength); // Example: Aero1 state: IDLE -> SPRAY
    strlcat_P(LongMessage, PSTR(" state: "), LongMessageLength);
    strlcat(LongMessage, toText_aeroTankState(State), LongMessageLength); // Each state name is copied before the next one is converted
    strlcat_P(LongMessage, PSTR(" -> "), LongMessageLength);
    strlcat(LongMessage, toText_aeroTankState(NewState), LongMessageLength);
    logToSerials(LongMessage, true, 3);
  }

  switch (NewState)
  {
  case AeroTankStates::DISABLED: // Turns off spray cycle and tank pressure monitoring, plants die within hours in this state!!
    if (State != NewState)
    {
      SprayEnabled = false;
      SpraySwitch->turnOff();
      Pump->stopPump();
    }
    break;
  case AeroTankStates::IDLE: // Spray cycle and tank pressure monitoring active
    if (State != NewState)
    {
      SprayEnabled = true;
      SpraySwitch->turnOff();
      Pump->stopPump();
    }
    if (Pump->getState() == PressurePumpStates::IDLE || Pump->getState() == PressurePumpStates::DISABLED)
    {                                                                        // Start spraying only when the pump is not busy
      uint32_t Interval = (DayMode ? DayInterval : NightInterval) * 60000UL; // Interval is in minutes
      if (millis() - SprayTimer >= Interval)
      { // Time to start spraying
        updateState(AeroTankStates::SPRAY);
        BlockOverWritingState = true;
      }
    }
    if (!BlockOverWritingState && Pump->getState() == PressurePumpStates::IDLE && FeedbackPressureSensor->getPressure() <= MinPressure)
    { // Refill tank: When the pump is idle AND the pressure is below the minimum. Not when a spray just started: the spray solenoid would stay open during the refill
      updateState(AeroTankStates::REFILL);
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::SPRAY: // Turns on spray solenoid
    if (State != NewState)
    {
      SprayEnabled = true;
      SpraySwitch->turnOn();
      SprayTimer = millis();
    }
    if (millis() - SprayTimer >= Duration * 1000)
    { // if time to stop spraying
      LastSprayPressure = FeedbackPressureSensor->getPressure();
      updateState(AeroTankStates::STOPSPRAY);
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::STOPSPRAY: // Closes the spray solenoid (Takes around ~0.5sec, check solenoid specification and adjust SpraySolenoidClosingDelay in Settings.h)
    if (State != NewState)
    {
      SpraySwitch->turnOff();
      SprayTimer = millis();
    }
    if (millis() - SprayTimer >= SpraySolenoidClosingDelay)
    {                        // Closing a solenoid takes time, wait for the spray solenoid to close before opening bypass solenoid to release pressure
      SprayTimer = millis(); // Start measuring the time since the last spray
      updateState(AeroTankStates::RELEASE);
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::RELEASE: // Release remaining pressure from the misting loop AND pump output side
    if (State != NewState)
    {
      Pump->startBlowOff();
    }
    if (Pump->getState() != PressurePumpStates::BLOWOFF && Pump->getState() != PressurePumpStates::BYPASSCLOSE)
    { // Wait until pump finishes blowing off and closes the bypass solenoid
      resumeState();
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::REFILL: // Refills the pressure tank. Re-enables the Spray cycle once finished.
    if (State != NewState)
    {
      Pump->startPump(true);
    }
    if (FeedbackPressureSensor->readPressure(false) >= MaxPressure)
    { // refill complete, target pressure reached
      updateState(AeroTankStates::RELEASE);
      BlockOverWritingState = true;
    }
    if (Pump->getState() == PressurePumpStates::IDLE || Pump->getState() == PressurePumpStates::DISABLED)
    { // refill failed, target pressure was not reached before the pump timeout
      resumeState();
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::DRAIN: // Drains the pressure tank. Will NOT re-enable the Spray cycle if it was disabled before draining.
    if (State != NewState)
    {
      Pump->turnBypassOn(true);
      SpraySwitch->turnOn();
    }
    if (FeedbackPressureSensor->readPressure(false) <= 0.1 || (Pump->getState() == PressurePumpStates::IDLE || Pump->getState() == PressurePumpStates::DISABLED))
    { // Pressure close to zero OR the pump's bypass solenoid reached it's maximum open time and closed itself
      if (Pump->getState() == PressurePumpStates::BYPASSOPEN)
        Pump->turnBypassOff();
      SpraySwitch->turnOff();
      if (SprayEnabled)
      {
        updateState(AeroTankStates::IDLE); // If spray cycle was enabled before draining: Return to IDLE (will trigger a refill)
      }
      else
      {
        updateState(AeroTankStates::DISABLED); // If spray cycle was disabled before draining: Return to DISABLED (plants will die)
      }
      BlockOverWritingState = true;
    }
    break;
  case AeroTankStates::MIX: // Opens bypass valve and turns on the pump to mix the reservoir. Re-enables the Spray cycle once finished.
    if (State != NewState)
    {
      Pump->startMixing();
    }
    if (Pump->getState() != PressurePumpStates::MIX)
    { // When mixing finished (Mixing runs till pump timeout)
      resumeState();
      BlockOverWritingState = true;
    }
    break;
  }

  if (State != NewState && !BlockOverWritingState)
  {
    State = NewState;
  }
}

void Aeroponics::resumeState()
{
  updateState(SprayEnabled ? AeroTankStates::IDLE : AeroTankStates::DISABLED);
}

AeroTankStates Aeroponics::getState()
{
  return State;
}

char *Aeroponics::getStateText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_aeroTankState(State);
  }
  else
  {
    return toText((int)State);
  }
}

void Aeroponics::sprayNow(bool UserRequest)
{
  if (UserRequest)
  {
    playSound(true);
  }
  if (State == AeroTankStates::IDLE || State == AeroTankStates::DISABLED)
  {
    updateState(AeroTankStates::SPRAY);
  }
}

void Aeroponics::sprayOff(bool UserRequest)
{
  if (UserRequest)
  {
    playSound(false);
  }
  if (State == AeroTankStates::SPRAY)
  {
    updateState(AeroTankStates::STOPSPRAY);
  }
  else
  {
    updateState(AeroTankStates::IDLE); // If spray cycle was enabled before: Return to IDLE
  }
}

void Aeroponics::refillTank()
{
  if (State == AeroTankStates::IDLE || State == AeroTankStates::DISABLED)
  {
    playSound(true);
    updateState(AeroTankStates::REFILL);
  }
}

void Aeroponics::drainTank()
{
  if (State == AeroTankStates::IDLE || State == AeroTankStates::DISABLED)
  {
    playSound(true);
    updateState(AeroTankStates::DRAIN);
  }
}

void Aeroponics::startMixing()
{
  if (State == AeroTankStates::IDLE || State == AeroTankStates::DISABLED)
  {
    playSound(true);
    updateState(AeroTankStates::MIX);
  }
}

void Aeroponics::setDayMode(bool Day)
{
  if (DayMode != Day)
  {
    DayMode = Day;
    playSound(DayMode);
  }
}

char *Aeroponics::getDayModeText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_onOff(DayMode);
  }
  else
  {
    return toText(DayMode);
  }
}

void Aeroponics::setDayInterval(uint16_t Interval)
{
  if (DayInterval != Interval && Interval > 0)
  {
    DayInterval = Interval;
    playSound(true);
  }
}

char *Aeroponics::getDayIntervalText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_minute(DayInterval);
  }
  else
  {
    return toText(DayInterval);
  }
}

void Aeroponics::setNightInterval(uint16_t Interval)
{
  if (NightInterval != Interval && Interval > 0)
  {
    NightInterval = Interval;
    playSound(true);
  }
}

char *Aeroponics::getNightIntervalText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_minute(NightInterval);
  }
  else
  {
    return toText(NightInterval);
  }
}

void Aeroponics::setDuration(float NewDuration)
{
  if (Duration != NewDuration && NewDuration > 0)
  {
    Duration = NewDuration;
    playSound(true);
  }
}

float Aeroponics::getDuration()
{
  return Duration;
}

char *Aeroponics::getDurationText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_second(Duration);
  }
  else
  {
    return toText(Duration);
  }
}

void Aeroponics::setSprayOnOff(bool SprayOn)
{
  if (SprayOn)
  {
    updateState(AeroTankStates::IDLE);
    playSound(true);
  }
  else
  {
    updateState(AeroTankStates::DISABLED);
    playSound(false);
  }
}

char *Aeroponics::sprayStateToText()
{
  return toText_onOff(SprayEnabled);
}

void Aeroponics::setMinPressure(float Pressure)
{
  if (MinPressure != Pressure && Pressure > 0)
  {
    MinPressure = Pressure;
    playSound(true);
  }
}

char *Aeroponics::getMinPressureText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_pressure(MinPressure);
  }
  else
  {
    return toText(MinPressure);
  }
}

void Aeroponics::setMaxPressure(float Pressure)
{
  if (MaxPressure != Pressure && Pressure > 0)
  {
    MaxPressure = Pressure;
    playSound(true);
  }
}

char *Aeroponics::getMaxPressureText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_pressure(MaxPressure);
  }
  else
  {
    return toText(MaxPressure);
  }
}

bool Aeroponics::getSprayEnabled()
{
  return SprayEnabled;
}

char *Aeroponics::getSprayEnabledText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_enabledDisabled(SprayEnabled);
  }
  else
  {
    return toText(SprayEnabled);
  }
}

float Aeroponics::getLastSprayPressure()
{
  return LastSprayPressure;
}

char *Aeroponics::getLastSprayPressureText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_pressure(LastSprayPressure);
  }
  else
  {
    return toText(LastSprayPressure);
  }
}

void Aeroponics::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}