/*! \file
 *  \brief     Default settings for each component within the module. Loaded when the Arduino starts.
 *  \details   Settings are stored in the EEPROM and kept between reboots. Stored values are updated by the commands received from ESPHome.
 *             The constants and global buffers at the top are not saved to the EEPROM, only the Settings struct is.
 *
 *             Changing a default value in this file does not change the values already stored in the EEPROM.
 *             To apply new defaults increase Version, or send the Main1_RD command (RESET button on the dashboard).
 *  \warning   EEPROM has a write limit of 100,000 cycles. Constantly updating variables inside a loop will wear out the EEPROM memory!
 *  \attention Update the Version number when you change the structure of the settings. This will overwrite the EEPROM stored settings with the sketch defaults from this file.
 *  \author    GrowBoxGuy
 *  \version   4.20
 */

#pragma once

#include "Arduino.h"

/**
 * \brief Version of the settings layout stored in the EEPROM
 * \details Increment this after changing the SAVED TO EEPROM section (the Settings struct) to force overwriting the stored settings in the Arduino's EEPROM.
 */
static const uint8_t Version = 5;

// NOT SAVED TO EEPROM

/** \name Global constants (not saved to EEPROM) */
///@{
static const uint8_t WordLength = 64;          ///< Default char* buffer length for storing a single word + null terminator. Memory intense!
static const uint8_t ShortMessageLength = 128; ///< Default char* buffer length for storing multiple words. Memory intense!
static const uint16_t LongMessageLength = 512; ///< Default char* buffer length for storing long text strings. Memory intense!
static const uint8_t QueueDepth = 16;          ///< Limits the maximum number of components allowed within a module. Memory intense!
static const uint8_t MovingAverageDepth = 10;  ///< Number of historical readings retained for calculating moving averages. Memory intense!
///@}

/** \name Global variables (not saved to EEPROM) */
///@{
extern char LongMessage[LongMessageLength];   ///< Temporary storage array for assembling long messages (Serial reporting to ESPHome)
extern char ShortMessage[ShortMessageLength]; ///< Temporary storage array for assembling short messages (Log entries, Error messages)
///@}

/** \name nRF24L01+ wireless transceiver (not saved to EEPROM) */
///@{
static const uint8_t WirelessCSNPin = 49;             ///< nRF24l01+ wireless transmitter CSN pin connection
static const uint8_t WirelessCEPin = 53;              ///< nRF24l01+ wireless transmitter CE pin connection
static const uint8_t WirelessDelay = 8;               ///< Retransmission delay step (250us increments), Max 15. 0 maps to 250us, 15 maps to 4000us.
static const uint8_t WirelessRetry = 10;              ///< Hardware retransmission retry limit before packet drops, Max 15.
static const uint8_t WirelessPayloadSize = 32;        ///< Size of the wireless packages exchanged with the Main module. Max 32 bytes are supported on nRF24L01+
static const uint16_t WirelessMessageTimeout = 500;   ///< (ms) Complete single package exchange cycle time limit window (including retries and delays).
static const uint16_t WirelessReceiveTimeout = 65000; ///< (ms) Offline designation delay threshold. Should be set several seconds longer than the child module's respective timeout values.
///@}

/**
 * \name Safety limits for values accepted from ESPHome commands (not saved to EEPROM)
 * Each Metric/Imperial pair must describe the same physical limit
 */
///@{
static const float MaxWeightMetric = 60.0f;       ///< (kg) Upper limit of every Hempy weight setting: set it to what your buckets can hold
static const float MaxWeightImperial = 130.0f;    ///< (lbs) Same limit in Imperial
static const float MaxSmallWeightMetric = 1.0f;   ///< (kg) Upper limit of the watering increment, evaporation target and drain target
static const float MaxSmallWeightImperial = 2.2f; ///< (lbs) Same limit in Imperial
static const float MaxPressureMetric = 8.0f;      ///< (bar) Upper limit of the Aero min/max pressure: set it to your pump/tank rating
static const float MaxPressureImperial = 116.0f;  ///< (psi) Same limit in Imperial
static const float MaxSprayDuration = 10.0f;      ///< (Sec) Upper limit of the Aero spray duration
static const uint16_t MaxPumpTimeOut = 600;       ///< (Sec) Upper limit of the Hempy pump timeout
///@}

// SAVED TO EEPROM - Settings struct
// If you change things here, increase the Version variable at the top of this file

/**
 * \brief Settings saved to the EEPROM
 * \details The whole struct is written to the EEPROM starting at address 0 by saveSettings() and read back by loadSettings().
 *          Every component receives a pointer to its own sub-struct and keeps references to its members,
 *          so a value changed at runtime is automatically part of the next saveSettings().
 *          The struct is packed: it has no padding bytes between the members.
 * \attention If you change anything in this struct increase Version.
 *            CompatibilityVersion has to stay the last member: loadSettings() reads it to check if the stored layout matches.
 */
typedef struct __attribute__((packed))
{
  bool Debug = false; ///< Logs debug messages to the serial output
  bool Metric = true; ///< Switch between Imperial and Metric units. If changed, manually update the default temperature and pressure values below.

  // initialized via Designated initializer https://riptutorial.com/c/example/18609/using-designated-initializers

  /** \brief Default settings of the Aeroponics module (sent to the module wirelessly) */
  struct AeroModuleSettings
  {
    float Duration;         ///< Spray length in seconds (Actual duration is ~0.5sec longer due to thread + solenoid execution overhead)
    float MaxPressure;      ///< Upper cut-off pressure point where the pump motor disengages
    float MinPressure;      ///< Lower cut-in pressure point where the pump motor engages
    uint16_t DayInterval;   ///< Misting interval in minutes while the daytime lighting profile runs
    uint16_t NightInterval; ///< Misting interval in minutes while the nighttime lighting profile runs
    uint16_t PumpTimeOut;   ///< (Sec) Maximum continuous run time of a single pump cycle
    uint16_t PrimingTime;   ///< (Sec) How long the bypass solenoid opens at startup to bleed air pockets
    uint8_t PumpSpeed;      ///< PWM duty cycle of the pump motor
  };
  struct AeroModuleSettings AeroModule1 = {.Duration = 3.0, .MaxPressure = 7.0, .MinPressure = 5.0, .DayInterval = 6, .NightInterval = 10, .PumpTimeOut = 420, .PrimingTime = 10, .PumpSpeed = 100}; ///< Aeroponics module defaults

  /** \brief AirPump default settings */
  struct AirPumpSettings
  {
    uint8_t Pin; ///< Relay control pin of the AC air pump
    bool State;  ///< true: ON, false: OFF
  };
  struct AirPumpSettings Ap1 = {.Pin = 23, .State = true}; ///< Air pump defaults

  /** \brief DHTSensor default settings
   * \details DHT1 is the flowering tent sensor (DAT pin 3), DHT2 is the vegetative tent sensor (DAT pin 4), and DHT3 is the external sensor (DAT pin 5).
   */
  struct DHTSensorSettings
  {
    uint8_t Pin;  ///< Data (DAT) pin mapped to the DHT sensor
    uint8_t Type; ///< Sensor model: 11 for DHT11, 12 for DHT12, 21 for DHT21/AM2301, 22 for DHT22
  };
  struct DHTSensorSettings DHT1 = {.Pin = 3, .Type = 22}; ///< Flowering tent temperature/humidity sensor defaults
  struct DHTSensorSettings DHT2 = {.Pin = 4, .Type = 22}; ///< Vegetative tent temperature/humidity sensor defaults
  struct DHTSensorSettings DHT3 = {.Pin = 5, .Type = 22}; ///< External temperature/humidity sensor defaults


  /** \brief Fan default settings */
  struct FanSettings
  {
    uint8_t OnOffPin; ///< Relay pin switching the fan on and off
    uint8_t SpeedPin; ///< Relay pin switching the fan speed; 0 = single-speed fan (no speed relay)
    bool State;       ///< true: ON, false: OFF
    bool HighSpeed;   ///< true: High speed, false: Low speed; ignored when SpeedPin is 0

    /** \brief Creates fan settings */
    FanSettings(uint8_t onOffPin, bool state, bool highSpeed, uint8_t speedPin = 0)
        : OnOffPin(onOffPin), SpeedPin(speedPin), State(state), HighSpeed(highSpeed) {}
  };
  struct FanSettings Fan1 = FanSettings(25, true, true);     ///< Flowering tent; SpeedPin defaults to 0
  struct FanSettings Fan2 = FanSettings(26, true, true);     ///< Vegetative tent; SpeedPin defaults to 0
  struct FanSettings FanE = FanSettings(27, true, true, 28); ///< Exhaust fan defaults

  /** \brief MainModule default settings */
  struct MainModuleSettings
  {
    bool SerialReportDate;   ///< Enable/disable printing timestamps to the Serial monitor output
    bool SerialReportMemory; ///< Enable/disable printing available dynamic free memory status to the Serial monitor output
  };
  struct MainModuleSettings Main1 = {.SerialReportDate = true, .SerialReportMemory = true}; ///< Main module defaults

  /** \brief Hempy module default settings (two buckets) */
  struct HempyModuleSettings
  {
    float StartWeight_B1;       ///< Bucket 1: Water at boot if the weight is below this
    float WateringIncrement_B1; ///< (kg/lbs) Bucket 1: Amount of water added per watering cycle
    float EvaporationTarget_B1; ///< (kg/lbs) Bucket 1: Water allowed to evaporate before the next watering
    float DrainTargetWeight_B1; ///< (kg/lbs) Bucket 1: Runoff weight that completes a watering run
    float MaxWeight_B1;         ///< Bucket 1: Safety limit, watering stops if exceeded
    float StartWeight_B2;       ///< Bucket 2: Water at boot if the weight is below this
    float WateringIncrement_B2; ///< (kg/lbs) Bucket 2: Amount of water added per watering cycle
    float EvaporationTarget_B2; ///< (kg/lbs) Bucket 2: Water allowed to evaporate before the next watering
    float DrainTargetWeight_B2; ///< (kg/lbs) Bucket 2: Runoff weight that completes a watering run
    float MaxWeight_B2;         ///< Bucket 2: Safety limit, watering stops if exceeded
    uint16_t PumpTimeOut_B1;    ///< (Sec) Bucket 1: Maximum continuous pump run time
    uint16_t DrainWaitTime_B1;  ///< (Sec) Bucket 1: Wait time for drainage after watering
    uint16_t PumpTimeOut_B2;    ///< (Sec) Bucket 2: Maximum continuous pump run time
    uint16_t DrainWaitTime_B2;  ///< (Sec) Bucket 2: Wait time for drainage after watering
    uint8_t PumpSpeed_B1;       ///< PWM duty cycle of the Bucket 1 pump
    uint8_t PumpSpeed_B2;       ///< PWM duty cycle of the Bucket 2 pump
  };
  struct HempyModuleSettings HempyModule1 = {.StartWeight_B1 = 18, .WateringIncrement_B1 = 0.1, .EvaporationTarget_B1 = 0.4, .DrainTargetWeight_B1 = 0.1, .MaxWeight_B1 = 20, .StartWeight_B2 = 16, .WateringIncrement_B2 = 0.3, .EvaporationTarget_B2 = 0.4, .DrainTargetWeight_B2 = 0.1, .MaxWeight_B2 = 20.0, .PumpTimeOut_B1 = 30, .DrainWaitTime_B1 = 300, .PumpTimeOut_B2 = 30, .DrainWaitTime_B2 = 300, .PumpSpeed_B1 = 40, .PumpSpeed_B2 = 40}; ///< Hempy module defaults

  /** \brief LightSensor default settings
   * \details Ls1 is the flowering tent sensor (D0 pin 6, analog A0), and Ls2 is the vegetative tent sensor (D0 pin 7, analog A1).
   * LightSensor1 D0 was moved from port 4 to 6 (Arduino digital pin 6).
   */
  struct LightSensorSettings
  {
    uint8_t DigitalPin; ///< Pin reading the digital output (D0) of the light sensor
    uint8_t AnalogPin;  ///< Pin reading the analog output (A0) of the light sensor
  };
  struct LightSensorSettings Ls1 = {.DigitalPin = 6, .AnalogPin = A0}; ///< Flowering tent light sensor defaults
  struct LightSensorSettings Ls2 = {.DigitalPin = 7, .AnalogPin = A1}; ///< Vegetative tent light sensor defaults

  /** \brief Lights default settings */
  struct LightsSettings
  {
    uint8_t RelayPin;        ///< Relay pin switching the LED driver power
    uint8_t DimmingPin;      ///< PWM pin driving the dimming optocoupler
    uint8_t DimmingLimit;    ///< Minimum dimming level (%), prevents drop-out or flickering. Look in LED driver specs
    uint8_t DimmingDuration; ///< Timeout of the temporary dimming in minutes
    uint8_t DimmingLevel;    ///< Brightness the temporary dimming dims to, 0 - 100%
    uint8_t Brightness;      ///< Brightness, 0 - 100%
    uint8_t OnHour;          ///< Timer: Turn on hour
    uint8_t OnMinute;        ///< Timer: Turn on minute
    uint8_t OffHour;         ///< Timer: Turn off hour
    uint8_t OffMinute;       ///< Timer: Turn off minute
    bool Status;             ///< true: ON, false: OFF
    bool TimerEnabled;       ///< Follow the On/Off schedule
  };
  struct LightsSettings Lt1 = {.RelayPin = 29, .DimmingPin = 11, .DimmingLimit = 10, .DimmingDuration = 10, .DimmingLevel = 10, .Brightness = 75, .OnHour = 4, .OnMinute = 20, .OffHour = 16, .OffMinute = 20, .Status = false, .TimerEnabled = false}; ///< Flowering tent light assembly defaults
  struct LightsSettings Lt2 = {.RelayPin = 24, .DimmingPin = 12, .DimmingLimit = 10, .DimmingDuration = 10, .DimmingLevel = 10, .Brightness = 75, .OnHour = 4, .OnMinute = 20, .OffHour = 22, .OffMinute = 20, .Status = false, .TimerEnabled = false}; ///< Vegetative tent light assembly defaults

  /** \brief ReservoirModule default settings (nothing is stored yet) */
  struct ReservoirModuleSettings
  {
  };
  struct ReservoirModuleSettings ReservoirMod1 = {}; ///< Reservoir module defaults

  /** \brief Sound default settings */
  struct SoundSettings
  {
    uint8_t Pin;  ///< Piezo buzzer red (+) pin
    bool Enabled; ///< Enable/Disable audible alerts
  };
  struct SoundSettings Sound1 = {.Pin = 2, .Enabled = true}; ///< Sound feedback defaults

  uint8_t CompatibilityVersion = Version; ///< Layout validation. Must remain the last variable in the struct.
} Settings;
static_assert(sizeof(Settings) <= E2END + 1, "Settings does not fit into the EEPROM");

/**
 * \brief Store the settings in the EEPROM
 * \details Only the bytes that changed are written (eeprom_update_block), which keeps the wear of the EEPROM low.
 * \param ToSave Pointer to the settings to store. They are written starting at EEPROM address 0
 * \attention Use cautiously, EEPROM has a write limit of 100,000 cycles
 */
void saveSettings(Settings *ToSave);

/**
 * \brief Load the settings from the EEPROM
 * \details Creates a new Settings object that starts with the sketch defaults.
 *          If the version stored in the EEPROM matches Version the stored values replace the defaults.
 *          Otherwise (empty EEPROM, or the layout changed) the defaults are written to the EEPROM.
 * \param ResetEEPROM true: Ignore the stored values, use the defaults from the sketch and overwrite the EEPROM with them
 * \return Pointer to the Settings object. It is created with new and never freed: it lives as long as the sketch runs
 */
Settings *loadSettings(bool ResetEEPROM = false);

/**
 * \brief Store the sketch default settings in the EEPROM and restart the sketch
 * \attention Does not return: after saving, the sketch restarts by jumping to the start of the program
 */
void restoreDefaults();