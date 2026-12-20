/*! \file
 *  \brief     Default Settings for each component within the Hempy module. Loaded when the Arduino starts.
 *  \details   Settings are stored in EEPROM and kept between reboots. Stored values are updated by the website controls on user interaction.
 *  \warning   EEPROM has a write limit of 100.000 cycles, constantly updating the variables inside a loop would wear out the EEPROM memory!
 *  \attention Update the Version number when you change the structure of the settings. This will overwrite the EEPROM stored settings with the sketch defaults from this file.
 *  \author    GrowBoxGuy
 *  \version   4.20
 */

#pragma once

#include <Arduino.h> // Defines the analog pin names (A0, A1..) and the integer types used below, so this header works no matter what is included before it

constexpr uint8_t Version = 20; ///< Increment this after changing the structure of the SAVED TO EEPROM section to force overwriting the stored settings in the Arduino's EEPROM.

// NOT SAVED TO EEPROM

/** \name Global constants
 *  \{
 */
constexpr uint8_t WordLength = 32;          ///< Default char * buffer length for storing a word + null terminator. Memory intense!
constexpr uint8_t ShortMessageLength = 64;  ///< Default char * buffer length for storing multiple words. Memory intense!
constexpr uint16_t LongMessageLength = 168; ///< Default char * buffer length for storing a long text. Memory intense!
constexpr uint8_t QueueDepth = 8;           ///< Maximum number of components in each report / refresh queue. The Hempy module reports 7 components (Sound, 2 weight sensors, 2 pumps, 2 buckets). Memory intense!

constexpr float MaxWeightMetric = 100.0f;      ///< (kg) Upper limit of the weight settings. Used by weightLimit(). Keep it the same as in the Main module
constexpr float MaxWeightImperial = 220.0f;    ///< (lbs) Upper limit of the weight settings. Used by weightLimit()
constexpr float MaxSmallWeightMetric = 10.0f;  ///< (kg) Upper limit of the watering increment, evaporation and drain targets. Used by smallWeightLimit()
constexpr float MaxSmallWeightImperial = 22.0f; ///< (lbs) Upper limit of the watering increment, evaporation and drain targets. Used by smallWeightLimit()
constexpr float MaxPressureMetric = 12.0f;     ///< (bar) Upper limit of the pressure settings. Used by pressureLimit(), the Hempy module has no pressure sensor
constexpr float MaxPressureImperial = 174.0f;  ///< (psi) Upper limit of the pressure settings. Used by pressureLimit(), the Hempy module has no pressure sensor
/** \} */

/** \name Global variables
 *  \{
 */
extern char LongMessage[LongMessageLength];   ///< Temp storage for assembling long messages (JSON reports)
extern char ShortMessage[ShortMessageLength]; ///< Temp storage for assembling short messages (Log entries, Error messages)
/** \} */

/** \name nRF24L01+ wireless receiver
 *  \{
 */
constexpr uint8_t WirelessCSNPin = 9;              ///< nRF24l01+ wireless transmitter CSN pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessCEPin = 10;              ///< nRF24l01+ wireless transmitter CE pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessChannel[6] = {"Hemp1"};  ///< This needs to be unique and match with the Name of the HempyModule_Web object in the MainModule_Web.cpp
constexpr uint8_t WirelessPayloadSize = 32;        ///< Size of the wireless packages exchanged with the Main module. Max 32 bytes are supported on nRF24L01+
constexpr uint16_t WirelessMessageTimeout = 500;   ///< (ms) One package should be exchanged within this timeout (Including retries and delays)
constexpr uint16_t WirelessReceiveTimeout = 60000; ///< (ms) If no packages are received from the Main module over this limit, try reseting the nRF24L01+ wireless receiver
/** \} */

// SAVED TO EEPROM - Settings struct
// If you change things here, increase the Version constant at the top of this file

/** \brief Settings saved to the EEPROM. Every component keeps references to its own part of it
 *  \details The struct is packed: the members are stored without padding bytes. Nested settings structs are listed before the values that use them
 */
typedef struct __attribute__((packed))
{
  // ====================================================================================
  // 1. LARGEST DATA TYPES FIRST (4-BYTE SIGNED LONGS / FLOATS)
  // ====================================================================================

  /** \brief Weight sensor (HX711 load cell amplifier) default settings */
  struct WeightSensorSettings
  {
    long Offset;    ///< Reading at 0 weight on the scale
    float Scale;    ///< Scale factor
    uint8_t DTPin;  ///< Weight sensor DT pin
    uint8_t SCKPin; ///< Weight sensor SCK pin
  };
  /** Bucket 1 Weight Sensor - Generate the calibration values using: https://github.com/growboxguy/Gbox420/blob/master/Test_Sketches/Test-WeightSensor_HempyBucketPlatforms/Test-WeightSensor_HempyBucketPlatforms.ino */
  struct WeightSensorSettings WeightB1 = {.Offset = -176962, .Scale = -22654.00, .DTPin = 4, .SCKPin = 6};
  /** Bucket 2 Weight Sensor - Generate the calibration values using: https://github.com/growboxguy/Gbox420/blob/master/Test_Sketches/Test-WeightSensor_HempyBucketPlatforms/Test-WeightSensor_HempyBucketPlatforms.ino */
  struct WeightSensorSettings WeightB2 = {.Offset = 377473, .Scale = -21506.86, .DTPin = 7, .SCKPin = 8};

  /** \brief Hempy bucket default settings */
  struct HempyBucketSettings
  {
    float EvaporationTarget;    ///< (kg/lbs) Amount of water that should evaporate before starting the watering cycles
    float MaxWeight;            ///< (kg/lbs) Maximum bucket weight -> The watering stops if reached
    float StartWeight;          ///< (kg/lbs) When the module starts up start watering if Bucket weight is below this. Set to 0 to instantly start watering until DrainTargetWeight is reached.
    float WateringIncrement;    ///< (kg/lbs) How much water to pump in one cycle, then wait for DrainWaitTime seconds before either starting a new pump cycle (DrainTargetWeight not reached) or considering the watering done (DrainTargetWeight reached)
    float DrainTargetWeight;    ///< (kg/lbs) Amount of water that should go to the waste reservoir after a watering cycle
    uint16_t DrainWaitTime;     ///< (sec) How long to wait after watering for the water to drain
    uint16_t WateringTimeLimit; ///< (sec) Limit for maximum Pump ON time during watering, cumulative during a watering cycle (multiple WATERING/DRAINING cycles)
    bool DisabledState;         ///< Store if the watering logic is disabled
  };
  struct HempyBucketSettings Bucket1 = {.EvaporationTarget = 0.4, .MaxWeight = 20.0, .StartWeight = 18.0, .WateringIncrement = 0.1, .DrainTargetWeight = 0.1, .DrainWaitTime = 180, .WateringTimeLimit = 60, .DisabledState = false}; ///< Bucket 1 defaults
  struct HempyBucketSettings Bucket2 = {.EvaporationTarget = 0.4, .MaxWeight = 20.0, .StartWeight = 18.0, .WateringIncrement = 0.1, .DrainTargetWeight = 0.1, .DrainWaitTime = 180, .WateringTimeLimit = 60, .DisabledState = false}; ///< Bucket 2 defaults

  // ====================================================================================
  // 2. MID-SIZE DATA TYPES (2-BYTE INT / 1-BYTE INT MIXED CLEANLY)
  // ====================================================================================

  /** \brief Water pump default settings */
  struct WaterPumpSettings
  {
    uint16_t PumpTimeOut;      ///< (sec) Max pump ON time (one WATERING cycle)
    uint8_t PumpPin;           ///< Pump PWM pin
    uint8_t Speed;             ///< Duty cycle of the PWM Motor speed
    uint8_t SpeedLimitLow;     ///< Duty cycle limit, does not allow lowering the speed too much. Avoids stalling the motor
    uint8_t SpeedLimitHigh;    ///< Duty cycle limit, does not allow raising the speed too high
    bool PumpPinNegativeLogic; ///< true - Relay turns on to LOW signal, false - Relay turns on to HIGH signal
    bool PumpEnabled;          ///< Enable/disable pump. false= Block running the pump
  };
  struct WaterPumpSettings HempyPump1 = {.PumpTimeOut = 30, .PumpPin = 3, .Speed = 100, .SpeedLimitLow = 30, .SpeedLimitHigh = 100, .PumpPinNegativeLogic = false, .PumpEnabled = true}; ///< Pump 1 (Bucket 1) defaults
  struct WaterPumpSettings HempyPump2 = {.PumpTimeOut = 30, .PumpPin = 5, .Speed = 100, .SpeedLimitLow = 30, .SpeedLimitHigh = 100, .PumpPinNegativeLogic = false, .PumpEnabled = true}; ///< Pump 2 (Bucket 2) defaults

  /** \brief Sound default settings */
  struct SoundSettings
  {
    uint8_t Pin;  ///< Piezo Buzzer red(+) cable
    bool Enabled; ///< Enable/Disable sound
  };
  struct SoundSettings Sound1 = {.Pin = 2, .Enabled = true}; ///< Piezo buzzer defaults

  // ====================================================================================
  // 3. PACKED DATA FLAGS AND GLOBALS
  // ====================================================================================

  /** \brief Hempy module default settings
   *  \details Regular bool members, so the constructor can take their memory addresses via & */
  struct HempyModuleSettings
  {
    bool SerialReportDate;         ///< Enable/disable reporting the current time to the Serial output
    bool SerialReportMemory;       ///< Enable/disable reporting the remaining free memory to the Serial output
    bool SerialReportJSONFriendly; ///< Enable/disable sending Text formatted reports to the Serial output
    bool SerialReportJSON;         ///< Enable/disable sending JSON formatted reports to the Serial output
    bool SerialReportWireless;     ///< Enable/disable sending wireless package exchange reports to the Serial output
  };
  struct HempyModuleSettings Hemp1 = {.SerialReportDate = true, .SerialReportMemory = true, .SerialReportJSONFriendly = true, .SerialReportJSON = true, .SerialReportWireless = true}; ///< Hempy module defaults

  bool Debug = true;  ///< Logs debug messages to serial and web outputs
  bool Metric = true; ///< Switch between Imperial/Metric units. If changed update the default weight values above too.

  uint8_t CompatibilityVersion = Version; ///< Should always be the last value stored.
} Settings;
static_assert(sizeof(Settings) <= E2END + 1, "Settings does not fit into the EEPROM");

/**
  \brief Store settings in EEPROM - Only updates changed bits
  \param ToSave The settings to store
  \attention Use cautiously, EEPROM has a write limit of 100.000 cycles
*/
void saveSettings(Settings *ToSave);

/**
  \brief Load settings from EEPROM
  \param ResetEEPROM - Force loading the defaults from the sketch and overwriting the EEPROM with it
  \return Pointer to the Settings object
*/
Settings *loadSettings(bool ResetEEPROM = false);

void restoreDefaults(); ///< Writes the sketch defaults to the EEPROM and restarts the Arduino, does not return
