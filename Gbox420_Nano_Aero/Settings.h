/*! \file
 *  \brief     Default settings for each component within the Aeroponics module. Loaded when the Arduino starts.
 *  \details   Settings are stored in EEPROM and kept between reboots. Changes made through the wireless commands update the in-memory settings and are saved to the EEPROM at the next one-minute refresh.
 *  \warning   EEPROM has a write limit of 100,000 cycles. saveSettings() only writes the bytes that changed, so an unchanged setting is never written.
 *  \attention Update the Version number when you change the structure of the settings. This will overwrite the EEPROM stored settings with the sketch defaults from this file.
 *  \author    GrowBoxGuy
 *  \version   4.20
 */

#pragma once

#include <Arduino.h> // Defines the analog pin names (A0, A1..) and the integer types used below, so this header works no matter what is included before it

constexpr uint8_t Version = 1; ///< Increment this after changing the structure of the SAVED TO EEPROM section to force overwriting the stored settings in the Arduino's EEPROM.

// NOT SAVED TO EEPROM

/** \name Global constants
 *  \{
 */
constexpr uint8_t WordLength = 32;          ///< Default char* buffer length for storing a single word + null terminator. Memory intense!
constexpr uint8_t ShortMessageLength = 64;  ///< Default char* buffer length for storing multiple words. Memory intense!
constexpr uint16_t LongMessageLength = 256; ///< Default char* buffer length for storing long text strings. Memory intense!
constexpr uint8_t QueueDepth = 8;           ///< Maximum number of components in each report / refresh queue. The Aeroponics module reports 5 components (Sound, pressure sensor, pump, weight sensor, Aeroponics). Memory intense!
constexpr uint8_t MovingAverageDepth = 10;  ///< Number of historical readings retained for calculating moving averages. Memory intense!

constexpr float MaxWeightMetric = 100.0f;       ///< (kg) Weight limit constant; currently unused by the Nano components
constexpr float MaxWeightImperial = 220.0f;     ///< (lbs) Weight limit constant; currently unused by the Nano components
constexpr float MaxSmallWeightMetric = 10.0f;   ///< (kg) Small-weight limit constant; currently unused by the Nano components
constexpr float MaxSmallWeightImperial = 22.0f; ///< (lbs) Small-weight limit constant; currently unused by the Nano components
constexpr float MaxPressureMetric = 8.0f;       ///< (bar) Pressure limit constant; currently unused by the Nano components
constexpr float MaxPressureImperial = 116.0f;   ///< (psi) Pressure limit constant; currently unused by the Nano components
/** \} */

/** \name Global variables
 *  \{
 */
extern char LongMessage[LongMessageLength];   ///< Temporary storage array for assembling long messages (JSON reports)
extern char ShortMessage[ShortMessageLength]; ///< Temporary storage array for assembling short messages (Log entries, Error messages)
/** \} */

/** \name nRF24L01+ wireless receiver
 *  \{
 */
constexpr uint8_t WirelessCSNPin = 9;              ///< nRF24L01+ wireless transceiver CSN pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessCEPin = 10;              ///< nRF24L01+ wireless transceiver CE pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessChannel[6] = {"Aero1"};  ///< Unique pipe address matching the corresponding AeroModule object definition in the Main module
constexpr uint8_t WirelessPayloadSize = 32;        ///< Size of the wireless packages exchanged with the Main module. Max 32 bytes are supported on nRF24L01+
constexpr uint16_t WirelessMessageTimeout = 500;   ///< (ms) Maximum time between received messages during an exchange before the first response is reloaded
constexpr uint16_t WirelessReceiveTimeout = 60000; ///< (ms) If no complete message exchange finishes within this limit, trigger an nRF24L01+ receiver reset sequence.
/** \} */

// SAVED TO EEPROM - Settings struct
// If you change things here, increase the Version constant at the top of this file

/** \brief Settings saved to the EEPROM. Every component keeps references to its own part of it
 *  \details The nested settings are plain structs: they are initialized with designated initializers, which only work on aggregates.
 *  Keep the initializer order the same as the member order.
 */
typedef struct __attribute__((packed))
{
  bool Debug = true;  ///< Logs debug messages to the serial output
  bool Metric = true; ///< Switch between Imperial and Metric units. If changed, manually update the default pressure values below.

  /** \brief Aeroponics module default settings */
  // TODO: Send these values from HA Dashboard
  struct AeroponicsModuleSettings
  {
    bool SerialReportDate;         ///< Stored serial-reporting option; currently unused by the Nano logging code
    bool SerialReportMemory;       ///< Stored serial-reporting option; currently unused by the Nano logging code
    bool SerialReportJSONFriendly; ///< Stored serial-reporting option; currently unused by the Nano logging code
    bool SerialReportJSON;         ///< Stored serial-reporting option; currently unused by the Nano logging code
    bool SerialReportWireless;     ///< Enable/disable wireless package exchange logging to the serial output
  };
  struct AeroponicsModuleSettings AeroModule1 = {.SerialReportDate = true, .SerialReportMemory = true, .SerialReportJSONFriendly = true, .SerialReportJSON = true, .SerialReportWireless = true}; ///< Aeroponics module defaults

  // TODO: CheckTankDrainingTimeout
  /** \brief Aeroponics default settings */
  struct AeroponicsSettings
  {
    float Duration;                     ///< Spray time in seconds (Actual duration is ~0.5sec longer due to thread + solenoid delay)
    float MinPressure;                  ///< (bar/psi) Turn on pump below this pressure
    float MaxPressure;                  ///< (bar/psi) Turn off pump above this pressure
    uint16_t SpraySolenoidClosingDelay; ///< (ms) Time required for the solenoid to close. To avoid draining the tank the bypass valve is not allowed to open until the Spray solenoid is closed
    uint16_t TankDrainingTimeout;       ///< (sec) Intended draining time; currently unused because draining ends when the pump bypass reaches BypassSolenoidMaxOpenTime
    uint16_t DayInterval;               ///< Spray every X minutes - When the lights are ON
    uint16_t NightInterval;             ///< Spray every X minutes - When the lights are OFF
    uint8_t SpraySolenoidPin;           ///< Relay controlling DC power to the solenoid
    bool SpraySolenoidNegativeLogic;    ///< true - Relay turns on to LOW signal, false - Relay turns on to HIGH signal
    bool SprayEnabled;                  ///< Enable/disable spraying cycle. Saved to the EEPROM at the next one-minute refresh: a disabled spray cycle stays disabled after a reset
  };
  struct AeroponicsSettings Aero1 = {.Duration = 1.0, .MinPressure = 5.0, .MaxPressure = 7.0, .SpraySolenoidClosingDelay = 600, .TankDrainingTimeout = 180, .DayInterval = 6, .NightInterval = 10, .SpraySolenoidPin = 5, .SpraySolenoidNegativeLogic = true, .SprayEnabled = true}; ///< Aeroponics defaults

  /** \brief PressureSensor default settings. The pressure is calculated as Ratio * (voltage - Offset) */
  struct PressureSensorSettings
  {
    float Offset; ///< Pressure sensor calibration: voltage reading at 0 pressure
    float Ratio;  ///< Pressure sensor voltage to pressure ratio
    uint8_t Pin;  ///< Pressure sensor Pin: Signal(yellow)
  };
  struct PressureSensorSettings Pres1 = {.Offset = 0.57, .Ratio = 2.7, .Pin = A7}; ///< Pressure sensor of the pressure tank

  /** \brief Sound default settings */
  struct SoundSettings
  {
    uint8_t Pin;  ///< Piezo Buzzer red(+) cable
    bool Enabled; ///< Enable/Disable sound
  };
  struct SoundSettings Sound1 = {.Pin = 2, .Enabled = true}; ///< Piezo buzzer defaults

  /** \brief PressurePump default settings */
  struct PressurePumpSettings
  {
    uint16_t BypassSolenoidMaxOpenTime;  ///< (sec) Max time the bypass can stay open
    uint16_t BypassSolenoidClosingDelay; ///< (ms) How long it takes for the solenoid to close
    uint16_t PumpTimeOut;                ///< (sec) Max pump run time
    uint16_t PrimingTime;                ///< (sec) For how long to keep the bypass solenoid on when starting the pump - Remove air bubbles from pump intake side
    uint16_t BlowOffTime;                ///< (sec) For how long to open the bypass solenoid on after turning the pump off - Release pressure from pump discharge side
    uint8_t PumpPin;                     ///< Pump relay pin
    uint8_t BypassSolenoidPin;           ///< Bypass solenoid relay pin
    uint8_t Speed;                       ///< Duty cycle of the PWM Motor speed
    uint8_t SpeedLimitLow;               ///< Duty cycle limit, does not allow lowering the speed too much. Avoids stalling the motor
    uint8_t SpeedLimitHigh;              ///< Maximum allowed speed to prevent over-revving
    bool PumpPinNegativeLogic;           ///< true - Relay turns on to LOW signal, false - Relay turns on to HIGH signal
    bool BypassSolenoidNegativeLogic;    ///< true - Relay turns on to LOW signal, false - Relay turns on to HIGH signal
    bool PumpEnabled;                    ///< Enable/disable pump. false = Block running the pump
  };
  struct PressurePumpSettings AeroPump1 = {.BypassSolenoidMaxOpenTime = 180, .BypassSolenoidClosingDelay = 600, .PumpTimeOut = 420, .PrimingTime = 10, .BlowOffTime = 3, .PumpPin = 3, .BypassSolenoidPin = 4, .Speed = 70, .SpeedLimitLow = 30, .SpeedLimitHigh = 100, .PumpPinNegativeLogic = false, .BypassSolenoidNegativeLogic = true, .PumpEnabled = true}; ///< High pressure pump defaults

  /** \brief WeightSensor default settings */
  struct WeightSensorSettings
  {
    long Offset;    ///< Reading at 0 weight on the scale
    float Scale;    ///< Scale factor
    uint8_t DTPin;  ///< Weight sensor DT pin
    uint8_t SCKPin; ///< Weight sensor SCK pin
  };
  struct WeightSensorSettings Weight1 = {.Offset = -288069, .Scale = -22280.70, .DTPin = A0, .SCKPin = A1}; ///< Tote weight sensor - Generate the calibration values using: https://github.com/growboxguy/Gbox420/tree/master/Test_Sketches/Test-WeightSensor_Aero

  uint8_t CompatibilityVersion = Version; ///< Structural layout validation indicator. This must strictly remain the terminal variable definition located inside the struct memory footprint.
} Settings;
static_assert(sizeof(Settings) <= E2END + 1, "Settings does not fit into the EEPROM");

/**
  \brief Store settings in EEPROM - Only updates changed bytes
  \param ToSave The settings to store
  \attention Use cautiously, EEPROM has a write limit of 100,000 cycles
*/
void saveSettings(Settings *ToSave);

/**
  \brief Load settings from EEPROM
  \param ResetEEPROM Force loading the defaults from the sketch and overwriting the EEPROM with them
  \return Pointer to a newly allocated Settings object containing the loaded or default settings
*/
Settings *loadSettings(bool ResetEEPROM = false);

void restoreDefaults(); ///< Writes the sketch defaults to the EEPROM and restarts the Arduino, does not return
