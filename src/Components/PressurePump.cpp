/*! \file
 *  \brief     Implementation of the PressurePump class, documented in PressurePump.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "PressurePump.h"

PressurePump::PressurePump(const __FlashStringHelper *Name, Module *Parent, Settings::PressurePumpSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      PumpEnabled(DefaultSettings->PumpEnabled),
      Speed(DefaultSettings->Speed),
      PumpTimeOut(DefaultSettings->PumpTimeOut),
      BypassSolenoidMaxOpenTime(DefaultSettings->BypassSolenoidMaxOpenTime),
      BypassSolenoidClosingDelay(DefaultSettings->BypassSolenoidClosingDelay),
      PrimingTime(DefaultSettings->PrimingTime),
      BlowOffTime(DefaultSettings->BlowOffTime)
{
  logToSerials(F(""), true, 0);  // New line
  logToSerials(F(""), false, 1); // Extra indentation
  PumpSwitch = new Switch_PWM(F("PumpPWM"), DefaultSettings->PumpPin, DefaultSettings->Speed, DefaultSettings->SpeedLimitLow, DefaultSettings->SpeedLimitHigh, DefaultSettings->PumpPinNegativeLogic);
  logToSerials(F(""), false, 1); // Extra indentation
  BypassSwitch = new Switch(F("BypassSolenoid"), DefaultSettings->BypassSolenoidPin, DefaultSettings->BypassSolenoidNegativeLogic);
  if (PumpEnabled)
  {
    State = PressurePumpStates::IDLE;
  }
  else
  {
    State = PressurePumpStates::DISABLED;
  }
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  logToSerials(F("PressurePump ready"), true, 3);
}

void PressurePump::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, getStateText());
  appendField(F("T"), getTimeOutText());
  appendField(F("P"), getPrimingTimeText());
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

void PressurePump::refresh_Sec()
{
  updateState();
}

void PressurePump::updateState()
{
  updateState(State);
}

void PressurePump::updateState(PressurePumpStates NewState)
{
  bool BlockOverWritingState = false; // Used when a state transitions to a new state
  if (State != NewState)
  {
    strlcpy_P(LongMessage, (PGM_P)Name, LongMessageLength); // Example: Pump1 state: IDLE -> PRIMING
    strlcat_P(LongMessage, PSTR(" state: "), LongMessageLength);
    strlcat(LongMessage, toText_pressurePumpState(State), LongMessageLength); // Each state name is copied before the next one is converted
    strlcat_P(LongMessage, PSTR(" -> "), LongMessageLength);
    strlcat(LongMessage, toText_pressurePumpState(NewState), LongMessageLength);
    logToSerials(LongMessage, true, 3);

    PumpTimer = millis(); // Start measuring the time spent in the new State
  }

  switch (NewState)
  {
  case PressurePumpStates::IDLE:
    if (State != NewState)
    {
      PumpSwitch->turnOff();
      BypassSwitch->turnOff();
    }
    break;
  case PressurePumpStates::PRIMING:
    if (State != NewState)
    {
      PumpSwitch->turnOn();
      BypassSwitch->turnOn();
    }
    if (millis() - PumpTimer > ((uint32_t)PrimingTime * 1000)) // Is it time to disable the Bypass solenoid
    {
      updateState(PressurePumpStates::RUNNING);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::RUNNING:
    if (State != NewState)
    {
      PumpSwitch->turnOn();
      BypassSwitch->turnOff();
    }
    if (millis() - PumpTimer > ((uint32_t)PumpTimeOut * 1000)) // Safety feature, During normal operation this should never be reached. The caller that turned on the pump should stop it before timeout is reached
    {
      logToSerials(getName(F("timeout")), true, 1);
      PumpEnabled = false;
      updateState(PressurePumpStates::BLOWOFF);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::BLOWOFF:
    if (State != NewState)
    {
      PumpSwitch->turnOff();
      BypassSwitch->turnOn();
    }
    if (millis() - PumpTimer > ((uint32_t)BlowOffTime * 1000)) // Is it time to disable the Bypass solenoid
    {
      updateState(PressurePumpStates::BYPASSCLOSE);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::BYPASSOPEN:
    if (State != NewState)
    {
      PumpSwitch->turnOff();
      BypassSwitch->turnOn();
    }
    if (millis() - PumpTimer > ((uint32_t)BypassSolenoidMaxOpenTime * 1000)) // Is it time to disable the Bypass solenoid
    {
      updateState(PressurePumpStates::BYPASSCLOSE);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::BYPASSCLOSE:
    if (State != NewState)
    {
      PumpSwitch->turnOff();
      BypassSwitch->turnOff();
    }
    if (millis() - PumpTimer > ((uint32_t)BypassSolenoidClosingDelay)) // Bypass is fully closed
    {
      if (PumpEnabled)
        updateState(PressurePumpStates::IDLE);
      else
        updateState(PressurePumpStates::DISABLED);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::MIX:
    if (State != NewState)
    {
      PumpSwitch->turnOn();
      BypassSwitch->turnOn();
    }
    if (millis() - PumpTimer > ((uint32_t)PumpTimeOut * 1000))
    {
      updateState(PressurePumpStates::BYPASSCLOSE);
      BlockOverWritingState = true;
    }
    break;
  case PressurePumpStates::DISABLED:
    if (State != NewState)
    {
      PumpSwitch->turnOff();
      BypassSwitch->turnOff();
      PumpEnabled = false;
    }
    break;
  }

  if (State != NewState && !BlockOverWritingState)
  {
    State = NewState;
  }
}

void PressurePump::startPump(bool ResetState)
{
  if (ResetState)
  {
    PumpEnabled = true;
  }
  if (PumpEnabled)
  {
    playSound(true);
    updateState(PressurePumpStates::PRIMING);
  }
}

void PressurePump::stopPump(bool ResetState)
{
  if (ResetState)
  {
    PumpEnabled = true;
  }
  if (State == PressurePumpStates::RUNNING)
  {
    playSound(false);
    updateState(PressurePumpStates::BLOWOFF);
  }
  else if ((State != PressurePumpStates::IDLE && State != PressurePumpStates::DISABLED) || (State == PressurePumpStates::DISABLED && ResetState))
  {
    playSound(false); // Only beep when there was something to stop: the Aeroponics logic calls this at the start of every IDLE state
    updateState(PressurePumpStates::BYPASSCLOSE);
  }
}

void PressurePump::disablePump()
{
  PumpEnabled = false;
  if (State == PressurePumpStates::DISABLED) // Already disabled
    return;
  playSound(false);
  if (State == PressurePumpStates::RUNNING)
  {
    updateState(PressurePumpStates::BLOWOFF);
  }
  else
  {
    updateState(PressurePumpStates::BYPASSCLOSE);
  }
}

void PressurePump::startBlowOff()
{
  updateState(PressurePumpStates::BLOWOFF);
}

void PressurePump::setSpeed(uint8_t DutyCycle) // Set PWM duty cycle
{
  PumpSwitch->setDutyCycle(DutyCycle);
}

void PressurePump::startMixing() // Mix the nutrient reservoir by turning on the bypass solenoid and the pump. Runs till the pump timeout
{
  PumpEnabled = true; // Explicitly re-enable: mixing is an explicit user action
  playSound(true);
  updateState(PressurePumpStates::MIX);
}

void PressurePump::turnBypassOn(bool KeepOpen)
{
  playSound(true);
  if (KeepOpen)
    updateState(PressurePumpStates::BYPASSOPEN);
  else
    updateState(PressurePumpStates::BLOWOFF);
}

void PressurePump::turnBypassOff()
{
  playSound(false);
  updateState(PressurePumpStates::BYPASSCLOSE);
}

PressurePumpStates PressurePump::getState()
{
  return State;
}

char *PressurePump::getStateText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_pressurePumpState(State);
  }
  else
  {
    return toText((int)State);
  }
}

bool PressurePump::getEnabledState()
{
  return PumpEnabled;
}

void PressurePump::setTimeOut(uint16_t NewTime)
{
  if (PumpTimeOut != NewTime && NewTime > 0)
  {
    PumpTimeOut = NewTime;
    playSound(true);
  }
}

int PressurePump::getTimeOut()
{
  return PumpTimeOut;
}

char *PressurePump::getTimeOutText(bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_second(PumpTimeOut);
  else
    return toText(PumpTimeOut);
}

void PressurePump::setPrimingTime(uint16_t NewTime)
{
  if (PrimingTime != NewTime && NewTime > 0)
  {
    PrimingTime = NewTime;
    playSound(true);
  }
}

int PressurePump::getPrimingTime()
{
  return PrimingTime;
}

char *PressurePump::getPrimingTimeText(bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_second(PrimingTime);
  else
    return toText(PrimingTime);
}

void PressurePump::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}
