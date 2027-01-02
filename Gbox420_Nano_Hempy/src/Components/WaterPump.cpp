/*! \file
 *  \brief     Implementation of the WaterPump class, documented in WaterPump.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "WaterPump.h"

WaterPump::WaterPump(const __FlashStringHelper *Name, Module *Parent, Settings::WaterPumpSettings *DefaultSettings)
    : Common(Name),
      Parent(Parent),
      PumpEnabled(DefaultSettings->PumpEnabled),
      Speed(DefaultSettings->Speed),
      PumpTimeOut(DefaultSettings->PumpTimeOut)
{
  logToSerials(F(""), true, 0);  // New line
  logToSerials(F(""), false, 1); // Extra indentation
  PumpSwitch = new Switch_PWM(F("PumpPWM"), DefaultSettings->PumpPin, DefaultSettings->Speed, DefaultSettings->SpeedLimitLow, DefaultSettings->SpeedLimitHigh, DefaultSettings->PumpPinNegativeLogic);
  if (PumpEnabled)
  {
    State = WaterPumpStates::IDLE;
  }
  else
  {
    State = WaterPumpStates::DISABLED;
  }
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  logToSerials(F("WaterPump ready"), true, 3);
}

void WaterPump::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, getStateText());
  appendField(F("T"), getTimeOutText());
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

void WaterPump::refresh_Sec()
{
  updateState();

  if (StartPumpRequested)
  {
    StartPumpRequested = false;
    startPump(true);
    logToSerials(getName(F("started")), true, 1);
  }
  if (StopPumpRequested)
  {
    StopPumpRequested = false;
    stopPump(true);
    logToSerials(getName(F("stopped")), true, 1);
  }
  if (DisablePumpRequested)
  {
    DisablePumpRequested = false;
    disablePump();
    logToSerials(getName(F("disabled")), true, 1);
  }
}

void WaterPump::updateState()
{
  updateState(State);
}

void WaterPump::updateState(WaterPumpStates NewState)
{
  if (State != NewState)
  {
    strlcpy_P(LongMessage, (PGM_P)Name, LongMessageLength); // Example: Pump1 state: IDLE -> RUNNING
    strlcat_P(LongMessage, PSTR(" state: "), LongMessageLength);
    strlcat(LongMessage, toText_waterPumpState(State), LongMessageLength); // Each state name is copied before the next one is converted
    strlcat_P(LongMessage, PSTR(" -> "), LongMessageLength);
    strlcat(LongMessage, toText_waterPumpState(NewState), LongMessageLength);
    logToSerials(LongMessage, true, 3);
    State = NewState;
    StateTimer = millis(); // Start measuring the time spent in the new State
  }

  switch (NewState)
  {
  case WaterPumpStates::DISABLED:
    PumpSwitch->turnOff();
    PumpEnabled = false;
    break;
  case WaterPumpStates::IDLE:
    PumpSwitch->turnOff();
    break;
  case WaterPumpStates::RUNNING:
    PumpSwitch->turnOn();
    if (millis() - StateTimer > ((uint32_t)PumpTimeOut * 1000)) // Safety feature, During normal operation this should never be reached. The caller that turned on the pump should stop it before timeout is reached
    {
      logToSerials(getName(F("timeout")), true, 1);
      updateState(WaterPumpStates::DISABLED);
    }
    break;
  }
}

void WaterPump::startPumpRequest() // Stores the request only, will apply the next time the Pump is refreshing
{
  StartPumpRequested = true;
}

void WaterPump::startPump(bool ResetState)
{
  if (ResetState)
    PumpEnabled = true; // Explicitly re-enable a disabled pump
  if (PumpEnabled)
  {
    playSound(true);
    updateState(WaterPumpStates::RUNNING);
  }
  else
  {
    logToSerials(getName(F("disabled, not starting")), true, 1);
  }
}

void WaterPump::stopPumpRequest() // Stores the request only, will apply the next time the Pump is refreshing
{
  StopPumpRequested = true;
}

void WaterPump::stopPump(bool ResetState)
{
  if ((State != WaterPumpStates::IDLE && State != WaterPumpStates::DISABLED) || (State == WaterPumpStates::DISABLED && ResetState))
  {
    playSound(false);
    if (PumpEnabled || ResetState)
    {
      updateState(WaterPumpStates::IDLE);
    }
    else
    {
      updateState(WaterPumpStates::DISABLED);
    }
  }
}

void WaterPump::disablePumpRequest() // Stores the request only, will apply the next time the Pump is refreshing
{
  DisablePumpRequested = true;
}

void WaterPump::disablePump()
{
  if (State != WaterPumpStates::DISABLED)
  {
    playSound(false);
    updateState(WaterPumpStates::DISABLED);
  }
}

void WaterPump::setSpeed(uint8_t DutyCycle) // Set PWM duty cycle
{
  PumpSwitch->setDutyCycle(DutyCycle);
}

uint8_t WaterPump::getSpeed() // Get PWM duty cycle
{
  return PumpSwitch->getDutyCycle();
}

char *WaterPump::getSpeedText(bool FriendlyFormat) // Get PWM duty cycle text
{
  return PumpSwitch->getDutyCycleText(FriendlyFormat);
}

WaterPumpStates WaterPump::getState()
{
  return State;
}

char *WaterPump::getStateText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_waterPumpState(State);
  }
  else
  {
    return toText((int)State);
  }
}

bool WaterPump::getEnabledState()
{
  return PumpEnabled;
}

void WaterPump::setTimeOut(uint16_t TimeOut)
{
  if (PumpTimeOut != TimeOut && TimeOut > 0)
  {
    PumpTimeOut = TimeOut;
    logToSerials(getName(F("timeout updated")), true, 1);
    playSound(true);
  }
}

int WaterPump::getTimeOut()
{
  return PumpTimeOut;
}

char *WaterPump::getTimeOutText(bool FriendlyFormat)
{
  if (FriendlyFormat)
    return toText_second(PumpTimeOut);
  else
    return toText(PumpTimeOut);
}

void WaterPump::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}
