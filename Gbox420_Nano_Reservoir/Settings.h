/*! \file
 *  \brief     Default Settings for each component within the Reservoir module. Loaded when the Arduino starts.
 *  \details   Settings are stored in EEPROM and kept between reboots. Stored values are updated by the website controls on user interaction.
 *  \warning   EEPROM has a write limit of 100,000 cycles. Constantly updating variables inside a loop will wear out the EEPROM memory!
 *  \attention Update the Version number when you change the structure of the settings. This will overwrite the EEPROM stored settings with the sketch defaults from this file.
 *  \author    GrowBoxGuy
 *  \version   4.20
 */

#pragma once

#include <Arduino.h> // Defines the analog pin names (A0, A1..) and the integer types used below, so this header works no matter what is included before it

constexpr uint8_t Version = 14; ///< Increment this after changing the structure of the SAVED TO EEPROM section to force overwriting the stored settings in the Arduino's EEPROM.

// NOT SAVED TO EEPROM

/** \name Global constants
 *  \{
 */
constexpr uint8_t WordLength = 32;          ///< Default char* buffer length for storing a single word + null terminator. Memory intense!
constexpr uint8_t ShortMessageLength = 64;  ///< Default char* buffer length for storing multiple words. Memory intense!
constexpr uint16_t LongMessageLength = 256; ///< Default char* buffer length for storing long text strings. Memory intense!
constexpr uint8_t QueueDepth = 8;           ///< Maximum number of components in each report / refresh queue. The Reservoir module reports 7 components (Sound, DHT, water temp, pH, TDS, 2 weight sensors). Memory intense!

/** \} */

/** \name Global variables
 *  \{
 */
extern char LongMessage[LongMessageLength];   ///< Temporary storage array for assembling long messages (JSON reports)
extern char ShortMessage[ShortMessageLength]; ///< Temporary storage array for assembling short messages (Log entries, Error messages)
extern char CurrentTime[WordLength];          ///< Buffer for storing the current time string in text format
/** \} */

/** \name nRF24L01+ wireless receiver
 *  \{
 */
constexpr uint8_t WirelessCSNPin = 9;              ///< nRF24l01+ wireless transmitter CSN pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessCEPin = 10;              ///< nRF24l01+ wireless transmitter CE pin - Pre-connected on RF-Nano
constexpr uint8_t WirelessChannel[6] = {"Res1"};   ///< Unique channel name matching the corresponding ReservoirModule_Web object definition inside MainModule_Web.cpp
constexpr uint8_t WirelessPayloadSize = 32;        ///< Size of the wireless packages exchanged with the Main module. Max 32 bytes are supported on nRF24L01+
constexpr uint16_t WirelessMessageTimeout = 500;   ///< (ms) Complete single package exchange cycle time limit window (including retries and delays).
constexpr uint16_t WirelessReceiveTimeout = 60000; ///< (ms) If no wireless packages arrive from the Main module within this limit, trigger an nRF24L01+ receiver reset sequence.
/** \} */

// SAVED TO EEPROM - Settings struct
// If you change things here, increase the Version constant at the top of this file

/** \brief Settings saved to the EEPROM. Every component keeps references to its own part of it
 *  \details The nested settings are plain structs without constructors or default member values: they are initialized with designated initializers,
 *  which only work on aggregates. Keep the initializer order the same as the member order.
 */
typedef struct __attribute__((packed))
{
  bool Debug = true;  ///< Logs debug messages to serial and web outputs
  bool Metric = true; ///< Switch between Imperial and Metric units. If changed, manually update the default temperature and pressure values below.

  /** \brief Reservoir module default settings */
  struct ReservoirModuleSettings
  {
    bool SerialReportDate;         ///< Enable/disable printing timestamps to the Serial monitor output
    bool SerialReportMemory;       ///< Enable/disable printing available dynamic free memory status to the Serial monitor output
    bool SerialReportJSONFriendly; ///< Enable/disable sending text formatted data streams to the Serial monitor output
    bool SerialReportJSON;         ///< Enable/disable streaming raw JSON formatted data strings to the Serial monitor output
    bool SerialReportWireless;     ///< Enable/disable outputting RF transceiver package exchange statistics to the Serial monitor
  };
  struct ReservoirModuleSettings Res1 = {.SerialReportDate = true, .SerialReportMemory = true, .SerialReportJSONFriendly = true, .SerialReportJSON = true, .SerialReportWireless = true}; ///< Reservoir module defaults

  /** \brief DHTSensor default settings */
  struct DHTSensorSettings
  {
    uint8_t Pin;  ///< DAT pin of the DHT sensor
    uint8_t Type; ///< Type defines the sensor type: 11 - DHT11, 12 - DHT12, 21 - DHT21 or AM2301 , 22 - DHT22
  };
  struct DHTSensorSettings DHT1 = {.Pin = 3, .Type = 22}; ///< Air temperature and humidity sensor around the reservoir

  /** \brief PHSensor default settings. The pH is calculated as Slope * analog reading + Intercept */
  struct PHSensorSettings
  {
    float Slope;     ///< Calibration: change of the pH per analog reading step
    float Intercept; ///< Calibration: pH at an analog reading of 0
    uint8_t Pin;     ///< pH sensor Po pin
  };
  struct PHSensorSettings PHSen1 = {.Slope = -0.031199, .Intercept = 22.557617, .Pin = A0}; ///< Update this to your own PH meter calibration values: https://sites.google.com/site/growboxguy/arduino/reservoir-module?authuser=0#h.p_PGMrIJ9iRr0c

  /** \brief TDSSensor default settings */
  struct TDSSensorSettings
  {
    uint8_t Pin;      ///< TDS sensor A pin: analog reading
    uint8_t PowerPin; ///< TDS sensor + pin: power is provided by an I/O pin, the sensor is only powered on while taking a reading
  };
  struct TDSSensorSettings TDS1 = {.Pin = A1, .PowerPin = A2}; ///< TDS sensor of the nutrient solution

  /** \brief Sound default settings */
  struct SoundSettings
  {
    uint8_t Pin;  ///< Piezo Buzzer red(+) cable
    bool Enabled; ///< Enable/Disable sound
  };
  struct SoundSettings Sound1 = {.Pin = 2, .Enabled = true}; ///< Piezo buzzer defaults

  /** \brief WaterTempSensor default settings */
  struct WaterTempSensorSettings
  {
    uint8_t Pin; ///< DS18B20 sensor yellow signal wire
  };
  struct WaterTempSensorSettings WTemp1 = {.Pin = 4}; ///< Data(yellow) - DS18B20 waterproof temp sensor

  /** \brief WeightSensor default settings */
  struct WeightSensorSettings
  {
    long Offset;    ///< Reading at 0 weight on the scale
    float Scale;    ///< Scale factor
    uint8_t DTPin;  ///< Weight sensor DT pin
    uint8_t SCKPin; ///< Weight sensor SCK pin
  };
  struct WeightSensorSettings Weight1 = {.Offset = 252769, .Scale = -21033.98, .DTPin = 5, .SCKPin = 6};    ///< Reservoir weight sensor. Update the calibration values here
  struct WeightSensorSettings WeightWR = {.Offset = 260682, .Scale = -22084.60, .DTPin = A3, .SCKPin = A4}; ///< Waste Reservoir Weight Sensor - Generate the calibration values using: https://github.com/growboxguy/Gbox420/blob/master/Test_Sketches/Test-WeightSensor_HempyWastePlatforms/Test-WeightSensor_HempyWastePlatforms.ino

  uint8_t CompatibilityVersion = Version; ///< Structural layout validation indicator. This must strictly remain the terminal variable definition located inside the struct memory footprint.
} Settings;

/**
  \brief Store settings in EEPROM - Only updates changed bits
  \param ToSave The settings to store
  \attention Use cautiously, EEPROM has a write limit of 100,000 cycles
*/
void saveSettings(Settings *ToSave);

/**
  \brief Load settings from EEPROM
  \param ResetEEPROM - Force loading the defaults from the sketch and overwriting the EEPROM with it
  \return Pointer to the Settings object
*/
Settings *loadSettings(bool ResetEEPROM = false);

void restoreDefaults(); ///< Writes the sketch defaults to the EEPROM and restarts the Arduino, does not return