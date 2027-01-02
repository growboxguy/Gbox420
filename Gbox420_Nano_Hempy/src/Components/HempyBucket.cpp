/*! \file
 *  \brief     Implementation of the HempyBucket class, documented in HempyBucket.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "HempyBucket.h"

HempyBucket::HempyBucket(const __FlashStringHelper *Name, Module *Parent, Settings::HempyBucketSettings &DefaultSettings, WeightSensor &BucketWeightSensor, WaterPump &BucketPump)
    : Common(Name),
      DisabledState(DefaultSettings.DisabledState),
      EvaporationTarget(DefaultSettings.EvaporationTarget),
      DrainTargetWeight(DefaultSettings.DrainTargetWeight),
      WateringIncrement(DefaultSettings.WateringIncrement),
      StartWeight(DefaultSettings.StartWeight),
      MaxWeight(DefaultSettings.MaxWeight),
      DrainWaitTime(DefaultSettings.DrainWaitTime),
      WateringTimeLimit(DefaultSettings.WateringTimeLimit),
      Parent(Parent),
      BucketWeightSensor(BucketWeightSensor),
      BucketPump(BucketPump)
{
  DryWeight = DefaultSettings.StartWeight; // Until first watering use StartWeight. After watering DryWeight is calculated from WetWeight - EvaporationTarget
  WetWeight = DryWeight + DefaultSettings.EvaporationTarget;
  if (DisabledState)
  {
    State = HempyStates::DISABLED;
  }
  else
  {
    State = HempyStates::IDLE;
  }
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("Hempy bucket ready"), true, 3);
}

void HempyBucket::report()
{
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"S\":\"%s\""), (PGM_P)Name, getStateText());
  appendField(F("D"), getDryWeightText());
  appendField(F("W"), getWetWeightText());
  appendField(F("M"), getMaxWeightText());
  appendField(F("WI"), getWateringIncrementText());
  appendField(F("ET"), getEvaporationTargetText());
  appendField(F("DT"), getDrainTargetWeightText());
  appendField(F("DW"), getDrainWaitTimeText());
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

void HempyBucket::refresh_Sec()
{
  if (State == HempyStates::WATERING || State == HempyStates::DRAINING)
  {
    updateState(State);
  }
  if (DisableRequested)
  {
    DisableRequested = false;
    disable();
  }
  if (StartWateringRequested)
  {
    StartWateringRequested = false;
    startWatering();
  }
  if (StopWateringRequested)
  {
    StopWateringRequested = false;
    stopWatering();
  }
}

void HempyBucket::refresh_FiveSec()
{
  updateState(State);
}

void HempyBucket::updateState(HempyStates NewState)
{
  HempyStates TargetState = NewState;
  bool ProcessUpdate = true;
  StateWeight = BucketWeightSensor.readWeight(); // Read the bucket weight once, used for the state transitions and reporting. A missing sensor would block 500 ms on every read

  while (ProcessUpdate)
  {
    ProcessUpdate = false;                        // Ensure update is processed once, unless the state changes again during the function execution
    bool ChangeDetected = (State != TargetState); // Detect if the state is changing

    if (ChangeDetected)
    {
      strlcpy(LongMessage, getName(F("state: ")), LongMessageLength); // Example: Bucket1 state: DRAINING -> IDLE
      strlcat(LongMessage, toText_hempyState(State), LongMessageLength);
      strlcat_P(LongMessage, PSTR(" -> "), LongMessageLength);
      strlcat(LongMessage, toText_hempyState(TargetState), LongMessageLength);
      logToSerials(LongMessage, true, 3);

      State = TargetState;
      StateTimer = millis();
      DisabledState = (State == HempyStates::DISABLED);
      if (State == HempyStates::IDLE || State == HempyStates::DISABLED || State == HempyStates::DRY)
      {
        DrainTracker = 0.0; // A watering that ended or was interrupted must not leave its partial results for the next one
        WateringTimer = 0;
      }
    }

    switch (State)
    {
    case HempyStates::DISABLED:
      if (ChangeDetected)
        BucketPump.disablePump();
      break;
    case HempyStates::DRY:
      if (ChangeDetected)
        BucketPump.stopPump(true);
      if (StateWeight >= WetWeight) // If the bucket has been refilled manually, go back to IDLE
      {
        TargetState = HempyStates::IDLE;
        ProcessUpdate = true;
      }
      break;
    case HempyStates::IDLE:
      if (ChangeDetected)
        BucketPump.stopPump(true);
      if (BucketPump.getState() != WaterPumpStates::DISABLED && StateWeight <= DryWeight)
      {
        TargetState = HempyStates::WATERING;
        ProcessUpdate = true;
      }
      break;
    case HempyStates::WATERING:
      if (ChangeDetected)
      {
        WateringTargetWeight = StateWeight + WateringIncrement; // Store the weight at the start of the watering cycle
        logToSerials(getName(F("Target:")), false, 3);
        logToSerials(toText_weight(WateringTargetWeight), true, 1);
        BucketPump.startPump(true);
      }

      // 1. Check for Target Weight Increment Reached
      if (StateWeight >= WateringTargetWeight) // Target overflow's worth of water was added, wait for it to drain
      {
        WateringTimer = WateringTimer + (millis() - StateTimer);
        TargetState = HempyStates::DRAINING;
        ProcessUpdate = true;
      }
      // 2. Check for Timeout or Pump Failure
      else if ((WateringTimer + (millis() - StateTimer) > ((uint32_t)WateringTimeLimit * 1000) || BucketPump.getState() == WaterPumpStates::DISABLED)) // Watering failed if: Timeout or pump failed
      {
        TargetState = HempyStates::DRY;
        ProcessUpdate = true;
      }
      // 3. Check for Max Weight safety limit
      else if (StateWeight >= MaxWeight) // The maximum weight was reached without reaching drain target
      {
        TargetState = HempyStates::IDLE;
        ProcessUpdate = true;
      }
      break;
    case HempyStates::DRAINING:
      if (ChangeDetected)
      {
        BucketPump.stopPump();
        DrainStartWeight = StateWeight; // Store the bucket weight at the start of the draining cycle, used to detect when the water has been drained
      }
      if (millis() - StateTimer > ((uint32_t)DrainWaitTime * 1000)) // Waiting for the water to drain
      {
        DrainTracker += DrainStartWeight - StateWeight; // Store the weight change
        if (Debug)
        {
          logToSerials(F("Drained:"), false, 3);
          logToSerials(toText(DrainTracker), false, 1);
          logToSerials(F("/"), false, 0);
          logToSerials(toText(DrainTargetWeight), true, 0);
        }
        if (DrainTracker >= DrainTargetWeight) // Check if target overflow weight is reached -> Watering completed
        {
          WetWeight = BucketWeightSensor.getWeight(); // Get the current weight of the bucket (wet weight)
          DryWeight = WetWeight - EvaporationTarget;  // Calculate the next watering weight
          if (DryWeight < StartWeight)                // Ensure the calculated DryWeight is not less than the user-configured StartWeight
            DryWeight = StartWeight;                  // Use the StartWeight from the UI as the minimum threshold
          TargetState = HempyStates::IDLE;            // DrainTracker and WateringTimer are reset when the IDLE state starts
        }
        else
        {
          TargetState = HempyStates::WATERING; // Continue watering
        }
        ProcessUpdate = true;
      }
      break;
    }
  }
}

void HempyBucket::disable() // Takes time: applying the state reads the weight sensor and switches the pump
{
  if (State != HempyStates::DISABLED)
  {
    updateState(HempyStates::DISABLED);
    logToSerials(getName(getStateText(true)), true, 1);
    playSound(false);
  }
}

void HempyBucket::disableRequest() // Stores the request only, will apply the next time the Hempy Bucket is refreshing
{
  DisableRequested = true;
}

void HempyBucket::startWatering()
{
  if (State != HempyStates::WATERING && State != HempyStates::DRAINING)
  {
    logToSerials(getName(F("watering")), true, 1);
    updateState(HempyStates::WATERING);
    playSound(true);
  }
}

void HempyBucket::startWateringRequest() // Stores the request only, will apply the next time the Hempy Bucket is refreshing
{
  StartWateringRequested = true;
}

void HempyBucket::stopWatering()
{
  if (State != HempyStates::IDLE)
  {
    updateState(HempyStates::IDLE);
    logToSerials(getName(F("stopped")), true, 1);
    playSound(true);
  }
}

void HempyBucket::stopWateringRequest() // Stores the request only, will apply the next time the Hempy Bucket is refreshing
{
  StopWateringRequested = true;
}

void HempyBucket::setMaxWeight(float Weight)
{
  if (MaxWeight != Weight)
  {
    MaxWeight = Weight;
    playSound(true);
  }
}

void HempyBucket::setEvaporationTarget(float newEvaporationTarget)
{
  if (EvaporationTarget != newEvaporationTarget)
  {
    DryWeight = max(StartWeight, WetWeight - newEvaporationTarget);
    EvaporationTarget = newEvaporationTarget;
    playSound(true);
  }
}

char *HempyBucket::getEvaporationTargetText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(EvaporationTarget);
  }
  else
  {
    return toText(EvaporationTarget);
  }
}

void HempyBucket::setDrainTargetWeight(float Weight)
{
  if (DrainTargetWeight != Weight)
  {
    DrainTargetWeight = Weight;
    playSound(true);
  }
}

char *HempyBucket::getDrainTargetWeightText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(DrainTargetWeight);
  }
  else
  {
    return toText(DrainTargetWeight);
  }
}

void HempyBucket::setDrainWaitTime(uint16_t Seconds)
{
  if (DrainWaitTime != Seconds)
  {
    DrainWaitTime = Seconds;
    playSound(true);
  }
}

uint16_t HempyBucket::getDrainWaitTime()
{
  return DrainWaitTime;
}

char *HempyBucket::getDrainWaitTimeText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_second(DrainWaitTime);
  }
  else
  {
    return toText(DrainWaitTime);
  }
}

HempyStates HempyBucket::getState()
{
  return State;
}

char *HempyBucket::getStateText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_hempyState(State);
  }
  else
  {
    return toText((int)State);
  }
}

void HempyBucket::setStartWeight(float Weight)
{
  if (StartWeight != Weight)
  {
    DryWeight = Weight;   // Reset dry weight - next watering will re-calculate it (WetWeight-EvaporationTarget)
    StartWeight = Weight; // In-memory setting; saved to the EEPROM at the next one-minute refresh
    playSound(true);
  }
}

float HempyBucket::getDryWeight()
{
  return DryWeight;
}

char *HempyBucket::getDryWeightText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(DryWeight);
  }
  else
  {
    return toText(DryWeight);
  }
}

float HempyBucket::getWetWeight()
{
  return WetWeight;
}

char *HempyBucket::getWetWeightText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(WetWeight);
  }
  else
  {
    return toText(WetWeight);
  }
}

char *HempyBucket::getMaxWeightText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(MaxWeight);
  }
  else
  {
    return toText(MaxWeight);
  }
}

void HempyBucket::setWateringIncrement(float Weight)
{
  if (WateringIncrement != Weight)
  {
    WateringIncrement = Weight;
    playSound(true);
  }
}

float HempyBucket::getWateringIncrement()
{
  return WateringIncrement;
}

char *HempyBucket::getWateringIncrementText(bool FriendlyFormat)
{
  if (FriendlyFormat)
  {
    return toText_weight(WateringIncrement);
  }
  else
  {
    return toText(WateringIncrement);
  }
}

void HempyBucket::tareDryWetWeight()
{
  DryWeight = StartWeight;
  WetWeight = MaxWeight; // Actual wet weight will be measured at the next watering
  logToSerials(getName(F("Dry/Wet tared")), true, 3);
  playSound(true);
}

void HempyBucket::playSound(bool On)
{
  if (Parent->SoundFeedback)
    Parent->SoundFeedback->playOnOffSound(On);
}
