/*! \file
 *  \brief     Hempy bucket watering logic
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "420Common.h"
#include "420Module.h"
#include "Sound.h"
#include "WeightSensor.h"
#include "WaterPump.h"

/**
  \brief Waters a Hempy bucket based on its weight
  \details State machine (HempyStates):
  - DISABLED: the watering logic is off
  - IDLE: waits until the bucket weight drops to DryWeight
  - WATERING: runs the pump until WateringIncrement of water was added
  - DRAINING: waits DrainWaitTime for the water to drain. When DrainTargetWeight has drained the watering is done
    (the wet weight is measured and the next DryWeight is WetWeight - EvaporationTarget), otherwise it waters again
  - DRY: watering failed (pump timeout or failure); returns to IDLE when the bucket is refilled manually

  The pump runtime is limited by WateringTimeLimit (cumulative over one watering) and the bucket weight by MaxWeight.
  The settings are references to the stored settings. Changes update the in-memory settings but are not
  automatically saved to the EEPROM.
*/
class HempyBucket : virtual public Common
{
public:
  /** \brief Constructor: sets up the state machine and subscribes to the report, one second and five second queues
   *  \param Name               Name of the instance, stored in flash: F("..")
   *  \param Parent             The module this component belongs to
   *  \param DefaultSettings    Stored settings of the bucket
   *  \param BucketWeightSensor The weight sensor under the bucket
   *  \param BucketPump         The pump watering the bucket */
  HempyBucket(const __FlashStringHelper *Name, Module *Parent, Settings::HempyBucketSettings &DefaultSettings, WeightSensor &BucketWeightSensor, WaterPump &BucketPump);

  void refresh_Sec() override;     ///< Runs the watering logic while watering and applies the requested disable / start / stop
  void refresh_FiveSec() override; ///< Runs the watering logic
  void report() override;          ///< Log the state, weights and settings in JSON format

  /** \brief Runs the state machine
   *  \details Reads the bucket weight once, then follows the state transitions until the state is stable
   *  \param NewState The state to switch to. Pass the current state to only refresh it */
  void updateState(HempyStates NewState);

  /** \brief Returns the current state */
  HempyStates getState();

  /**
    \brief Returns the current state as text
    \param FriendlyFormat true - state name, false (default) - state number
    \return Pointer to a shared text buffer
  */
  char *getStateText(bool FriendlyFormat = false);

  /** \brief Disable watering logic - Takes time to apply */
  void disable();

  /** \brief Signals to disable the watering logic at the next refresh - Runs fast */
  void disableRequest();

  /** \brief Turn on the water pump, run until the target weight is reached */
  void startWatering();

  /** \brief Signals to start watering at the next refresh - Runs fast */
  void startWateringRequest();

  /** \brief Turn off the water pump. Also re-enables a disabled bucket */
  void stopWatering();

  /** \brief Signals to stop watering at the next refresh - Runs fast */
  void stopWateringRequest();

  /**
    \brief Sets the weight decrease between waterings and recalculates the dry weight
    \param Weight New evaporation target
  */
  void setEvaporationTarget(float Weight);

  /**
    \brief Returns the evaporation target as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getEvaporationTargetText(bool FriendlyFormat = false);

  /**
    \brief Sets the maximum bucket weight: the watering stops above it
    \param Weight New maximum weight
  */
  void setMaxWeight(float Weight);

  /**
    \brief Sets the amount of water that should drain out of the bucket after a watering
    \param Weight New drain target
  */
  void setDrainTargetWeight(float Weight);

  /**
    \brief Returns the drain target as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getDrainTargetWeightText(bool FriendlyFormat = false);

  /**
    \brief Sets how long to wait after watering for the water to drain
    \param Seconds Drain wait time in seconds
  */
  void setDrainWaitTime(uint16_t Seconds);

  /** \brief Returns the drain wait time in seconds */
  uint16_t getDrainWaitTime();

  /**
    \brief Returns the drain wait time as text
    \param FriendlyFormat true - with the "sec" unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getDrainWaitTimeText(bool FriendlyFormat = false);

  /** \brief Returns the bucket weight at which the next watering starts */
  float getDryWeight();

  /**
    \brief Returns the dry weight as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getDryWeightText(bool FriendlyFormat = false);

  /**
    \brief Sets the lowest allowed dry weight and resets the current dry weight to it
    \param Weight New minimum dry weight
  */
  void setStartWeight(float Weight);

  /** \brief Returns the bucket weight measured after the last watering */
  float getWetWeight();

  /**
    \brief Returns the wet weight as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getWetWeightText(bool FriendlyFormat = false);

  /**
    \brief Returns the maximum weight as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getMaxWeightText(bool FriendlyFormat = false);

  /**
    \brief Sets the amount of water to add in one watering cycle
    \param Weight New watering increment
  */
  void setWateringIncrement(float Weight);

  /** \brief Returns the watering increment */
  float getWateringIncrement();

  /**
    \brief Returns the watering increment as text
    \param FriendlyFormat true - with a unit, false (default) - number only
    \return Pointer to ShortMessage
  */
  char *getWateringIncrementText(bool FriendlyFormat = false);

  /** \brief Resets the dry weight to StartWeight and the wet weight to MaxWeight */
  void tareDryWetWeight();

private:
  uint32_t WateringTimer = 0;          ///< Tracks total watering time in ms (From Dry to Wet)
  uint32_t StateTimer = millis();      ///< Measures how much time is spent in a state
  float StateWeight = 0.0;             ///< Bucket weight read at the latest state update
  float DrainTracker = 0.0;            ///< Store how much water has drained during watering (multiple watering cycles)
  bool DisableRequested = false;       ///< Signals to disable the watering logic
  bool StartWateringRequested = false; ///< Signals to start watering
  bool StopWateringRequested = false;  ///< Signals to stop watering
  bool &DisabledState;                 ///< Reference to the stored disabled state
  float &EvaporationTarget;            ///< Reference to the evaporation target
  float &DrainTargetWeight;            ///< Reference to the drain target
  float &WateringIncrement;            ///< Reference to the amount of water added in one watering cycle
  float &StartWeight;                  ///< Reference to the initial dry weight
  float &MaxWeight;                    ///< Reference to the maximum weight -> Disable watering logic above it
  uint16_t &DrainWaitTime;             ///< Reference to the drain wait time (sec)
  uint16_t &WateringTimeLimit;         ///< Reference to the watering time limit (sec)
  float DrainStartWeight = 0.0;        ///< Store the bucket weight at the start of the draining cycle, used to detect when the water has been drained
  float WateringTargetWeight = 0.0;    ///< Store the weight at the start of the watering cycle, used to track how much water is being added
  float DryWeight = 0.0;               ///< Bucket dry weight
  float WetWeight = 0.0;               ///< Bucket wet weight

protected:
  Module *Parent;                        ///< The module this component belongs to
  WeightSensor &BucketWeightSensor;      ///< Reference to the weight sensor
  WaterPump &BucketPump;                 ///< Reference to the water pump
  HempyStates State = HempyStates::IDLE; ///< Current state of the watering logic

  /** \brief Plays the on or off sound, if the module has a Sound component
   *  \param On true - on sound, false - off sound */
  void playSound(bool On);
};
