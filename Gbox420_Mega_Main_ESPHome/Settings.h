#pragma once

/*!
 *  \brief     Default Settings for each component within the module. Loaded when the Arduino starts.
 *  \details   Settings are stored in EEPROM and kept between reboots. Stored values are updated by the website controls on user interaction.
 *  \warning   EEPROM has a write limit of 100,000 cycles. Constantly updating variables inside a loop will wear out the EEPROM memory!
 *  \attention Update the Version number when you change the structure of the settings. This will overwrite the EEPROM stored settings with the sketch defaults from this file.
 *  \author    GrowBoxGuy
 *  \version   4.20
 */

#include "Arduino.h"

static const uint8_t Version = 1; ///< Increment this after changing the SAVED TO EEPROM section to force overwriting the stored settings in the Arduino's EEPROM.

///< NOT SAVED TO EEPROM

///< Global constants
static const uint8_t WordLength = 32;           ///< Default char* buffer length for storing a single word + null terminator. Memory intense!
static const uint8_t ShortMessageLength = 128;  ///< Default char* buffer length for storing multiple words. Memory intense!
static const uint16_t LongMessageLength = 1280; ///< Default char* buffer length for storing long text strings. Memory intense!
static const uint8_t LogDepth = 4;              ///< Total number of log entries displayed on the website. Note: A maximum of 1024 bits can be transferred during a Website Refresh/Load event.
static const uint8_t QueueDepth = 16;           ///< Limits the maximum number of components allowed within a module. Memory intense!
static const uint8_t MovingAverageDepth = 10;   ///< Number of historical readings retained for calculating moving averages. Memory intense!
static const uint8_t NTPTimeout = 15;           ///< (Sec) Network Time Protocol response timeout window used during the ESP-link reset sequence.

///< Global variables
extern char LongMessage[LongMessageLength];   ///< Temporary storage array for assembling long messages (REST API - Google Sheets reporting)
extern char ShortMessage[ShortMessageLength]; ///< Temporary storage array for assembling short messages (Log entries, Error messages)

///< nRF24L01+ wireless receiver
static const uint8_t WirelessCSNPin = 49;             ///< nRF24l01+ wireless transmitter CSN pin connection
static const uint8_t WirelessCEPin = 53;              ///< nRF24l01+ wireless transmitter CE pin connection
static const uint8_t WirelessDelay = 8;               ///< Retransmission delay step (250us increments), Max 15. 0 maps to 250us, 15 maps to 4000us.
static const uint8_t WirelessRetry = 10;              ///< Hardware retransmission retry limit before packet drops, Max 15.
static const uint8_t WirelessPayloadSize = 32;        ///< Size of the wireless packages exchanged with the Main module. Max 32 bytes are supported on nRF24L01+
static const uint16_t WirelessMessageTimeout = 500;   ///< (ms) Complete single package exchange cycle time limit window (including retries and delays).
static const uint16_t WirelessReceiveTimeout = 65000; ///< (ms) Offline designation delay threshold. Should be set several seconds longer than the child module's respective timeout values.

///< Safety limits for values accepted from ESPHome commands. Each Metric/Imperial pair must describe the same physical limit
static const float MaxWeightMetric = 60.0f;       ///< (kg) Upper limit of every Hempy weight setting: set it to what your buckets can hold
static const float MaxWeightImperial = 130.0f;    ///< (lbs) Same limit in Imperial
static const float MaxSmallWeightMetric = 1.0f;   ///< (kg) Upper limit of the watering increment, evaporation target and drain target
static const float MaxSmallWeightImperial = 2.2f; ///< (lbs) Same limit in Imperial
static const float MaxPressureMetric = 8.0f;      ///< (bar) Upper limit of the Aero min/max pressure: set it to your pump/tank rating
static const float MaxPressureImperial = 14.5f;   ///< (psi) Same limit in Imperial
static const float MaxSprayDuration = 10.0f;      ///< (Sec) Upper limit of the Aero spray duration
static const uint16_t MaxPumpTimeOut = 600;       ///< (Sec) Upper limit of the Hempy pump timeout

///< SAVED TO EEPROM - Settings struct
///< If you change things here, increase the Version variable at the top of this file

struct __attribute__((packed)) Settings
{
  bool Debug = false; ///< Logs debug messages to serial and web outputs
  bool Metric = true; ///< Switch between Imperial and Metric units. If changed, manually update the default temperature and pressure values below.

  // initialized via Designated initializer https://riptutorial.com/c/example/18609/using-designated-initializers
  struct AeroModuleSettings ///< AeroModule default settings
  {
    float Duration;           ///< Spray length in seconds (Actual duration is ~0.5sec longer due to thread + solenoid execution overhead)
    float MaxPressure;        ///< Upper cut-off pressure point where the pump motor disengages
    float MinPressure;        ///< Lower cut-in pressure point where the pump motor engages
    uint16_t DayInterval;     ///< Misting interval in minutes while the daytime lighting profile runs
    uint16_t NightInterval;   ///< Misting interval in minutes while the nighttime lighting profile runs
    uint16_t PumpTimeOut;     ///< (Sec) Maximum continuous run time of a single pump cycle
    uint16_t PrimingTime;     ///< (Sec) How long the bypass solenoid opens at startup to bleed air pockets
    uint8_t PumpSpeed;        ///< PWM duty cycle of the pump motor
    bool PressureTankPresent; ///< Is a pressure tank part of the piping?
  };
  struct AeroModuleSettings AeroModule1 = {.Duration = 3.0, .MaxPressure = 7.0, .MinPressure = 5.0, .DayInterval = 6, .NightInterval = 10, .PumpTimeOut = 420, .PrimingTime = 10, .PumpSpeed = 100, .PressureTankPresent = true};

  struct AirPumpSettings ///< AirPump default settings
  {
    uint8_t Pin; ///< Relay control pin of the AC air pump
    bool State;  ///< true: ON, false: OFF
  };
  struct AirPumpSettings Ap1 = {.Pin = 23, .State = true};

  struct DHTSensorSettings ///< DHTSensor default settings
  {
    uint8_t Pin;  ///< Data (DAT) pin mapped to the DHT sensor
    uint8_t Type; ///< Sensor model: 11 for DHT11, 12 for DHT12, 21 for DHT21/AM2301, 22 for DHT22
  };
  struct DHTSensorSettings DHT1 = {.Pin = 3, .Type = 22};

  struct FanSettings ///< Fan default settings
  {
    uint8_t OnOffPin; ///< Relay pin switching the fan on and off
    uint8_t SpeedPin; ///< Relay pin switching the fan speed
    bool State;       ///< true: ON, false: OFF
    bool HighSpeed;   ///< true: High speed, false: Low speed
  };
  struct FanSettings FanI = {.OnOffPin = 25, .SpeedPin = 26, .State = true, .HighSpeed = true};
  struct FanSettings FanE = {.OnOffPin = 27, .SpeedPin = 28, .State = true, .HighSpeed = true};

  struct MainModuleSettings ///< MainModule default settings
  {
    bool SerialReportDate;   ///< Enable/disable printing timestamps to the Serial monitor output
    bool SerialReportMemory; ///< Enable/disable printing available dynamic free memory status to the Serial monitor output
  };
  struct MainModuleSettings Main1 = {.SerialReportDate = true, .SerialReportMemory = true};

  struct HempyModuleSettings ///< Hempy default settings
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
  struct HempyModuleSettings HempyModule1 = {.StartWeight_B1 = 16, .WateringIncrement_B1 = 0.3, .EvaporationTarget_B1 = 2.0, .DrainTargetWeight_B1 = 0.1, .MaxWeight_B1 = 20, .StartWeight_B2 = 16, .WateringIncrement_B2 = 0.3, .EvaporationTarget_B2 = 2.0, .DrainTargetWeight_B2 = 0.1, .MaxWeight_B2 = 20.0, .PumpTimeOut_B1 = 60, .DrainWaitTime_B1 = 300, .PumpTimeOut_B2 = 60, .DrainWaitTime_B2 = 300, .PumpSpeed_B1 = 35, .PumpSpeed_B2 = 35};

  struct LightSensorSettings ///< LightSensor default settings
  {
    uint8_t DigitalPin; ///< Pin reading the digital output (D0) of the light sensor
    uint8_t AnalogPin;  ///< Pin reading the analog output (A0) of the light sensor
  };
  struct LightSensorSettings Ls1 = {.DigitalPin = 4, .AnalogPin = A0};

  struct LightsSettings ///< Lights default settings
  {
    uint8_t RelayPin;        ///< Relay pin switching the LED driver power
    uint8_t DimmingPin;      ///< PWM pin driving the dimming optocoupler
    uint8_t DimmingLimit;    ///< Minimum dimming level, prevents drop-out or flickering
    uint8_t DimmingDuration; ///< Duration of dimming transitions in minutes
    uint8_t Brightness;      ///< Brightness, 0 - 100%
    uint8_t OnHour;          ///< Timer: Turn on hour
    uint8_t OnMinute;        ///< Timer: Turn on minute
    uint8_t OffHour;         ///< Timer: Turn off hour
    uint8_t OffMinute;       ///< Timer: Turn off minute
    bool Status;             ///< true: ON, false: OFF
    bool TimerEnabled;       ///< Follow the On/Off schedule
  };
  struct LightsSettings Lt1 = {.RelayPin = 29, .DimmingPin = 11, .DimmingLimit = 16, .DimmingDuration = 10, .Brightness = 75, .OnHour = 4, .OnMinute = 20, .OffHour = 16, .OffMinute = 20, .Status = false, .TimerEnabled = true};
  struct LightsSettings Lt2 = {.RelayPin = 24, .DimmingPin = 12, .DimmingLimit = 6, .DimmingDuration = 10, .Brightness = 55, .OnHour = 4, .OnMinute = 20, .OffHour = 16, .OffMinute = 20, .Status = false, .TimerEnabled = false};

  struct ReservoirModuleSettings ///< ReservoirModule default settings
  {
  };
  struct ReservoirModuleSettings ReservoirMod1 = {};

  struct SoundSettings ///< Sound default settings
  {
    uint8_t Pin;  ///< Piezo buzzer red (+) pin
    bool Enabled; ///< Enable/Disable audible alerts
  };
  struct SoundSettings Sound1 = {.Pin = 2, .Enabled = true};

  uint8_t CompatibilityVersion = Version; ///< Layout validation. Must remain the last variable in the struct.
};

static_assert(sizeof(Settings) <= E2END + 1, "Settings does not fit into the EEPROM");

/**
  \brief Store settings in EEPROM - Only updates changed bytes
  \attention Use cautiously, EEPROM has a write limit of 100,000 cycles
*/
void saveSettings(Settings *ToSave);

/**
  \brief Load settings from EEPROM
  \param ResetEEPROM - Force loading the defaults from the sketch and overwriting the EEPROM with it
  \return Pointer to the Settings object
*/
Settings *loadSettings(bool ResetEEPROM = false);

/**
  \brief Store the sketch default settings in EEPROM
  \attention Restarts the Arduino sketch!
*/
void restoreDefaults();
