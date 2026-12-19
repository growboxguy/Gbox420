/*! \file
 *  \brief     Grow tent monitoring and controlling sketch.
    \brief     Main module for Mega2560 + ESP8266 running ESPHome, communicating over Serial0 (RX/TX)
 *  \details   To change the default pin layout / startup settings navigate to: Settings.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */
// TODO:
// Alerts
// Sketch.yaml point to guide for documentation
// SerialReport parameters for RF24

#include "Arduino.h"                        // Arduino core library
#include <TimeLib.h>                        // Keeping track of time
#include <avr/wdt.h>                        // Watchdog timer for detecting a crash and automatically resetting the board
#include <avr/boot.h>                       // Watchdog timer related bug fix
#include <Thread.h>                         // Logic threading for function timing
#include <StaticThreadController.h>         // Grouping multiple threads
#include "SerialLog.h"                      // Logging to Serial and ESP-link console
#include "Settings.h"                       // EEPROM settings management
#include "src/Modules_Web/MainModule_Web.h" // Main box features and web module
#include <SPI.h>                            // Hardware SPI communication
#include <RF24.h>                           // nRF24L01 wireless radio driver - https://github.com/maniacbug/RF24

// Global variable initialization
char LongMessage[LongMessageLength] = "";   ///< Temp storage for assembling long messages for Serial reporting
char ShortMessage[ShortMessageLength] = ""; ///< Temp storage for assembling short text messages (Log entries, Error messages,..etc)

// Component initialization
HardwareSerial &ArduinoSerial = Serial;    ///< Reference to the Arduino Serial output : Mega 2560 Rev3	Serial:0(RX) 1(TX) also showed on USB, Serial1:19(RX1) 18(TX1), Serial2:17(RX2), 16(TX2), Serial4:15(RX3) 14(TX3)
MainModule *Main1;                         ///< Represents a Grow Box with all components (Lights, DHT sensors, Power sensor, Aero/Hempy/Reservoir wireless modules,..etc)
Settings *ModuleSettings = loadSettings(); ///< Loads the settings from the EEPROM before setup() runs. If the EEPROM is empty it is initialized with the defaults from Settings.h
bool &Debug = ModuleSettings->Debug;       ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
bool &Metric = ModuleSettings->Metric;     ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch
static bool SettingsChanged = false;       ///< Set after a command, saved to EEPROM within a minute

RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< Wireless communication with Modules over nRF24L01+

// Thread initialization
Thread OneSecThread = Thread();                                                        ///< Thread that triggers every second to run the run1sec() function
Thread FiveSecThread = Thread();                                                       //< Thread that triggers every 5 seconds to run the run5sec() function
Thread MinuteThread = Thread();                                                        //< Thread that triggers every minute to run the run1min() function
StaticThreadController<3> ThreadControl(&OneSecThread, &FiveSecThread, &MinuteThread); ///< Controller for managing the three threads above

void setup()
{                               ///< Setup code, runs once:
  MCUSR = 0;                    ///< Clear MCU Status Register
  wdt_disable();                ///< Disable watchdog
  ArduinoSerial.begin(115200);  ///< Match ESPHome UART baud rate (115200 on both sides)
  pinMode(LED_BUILTIN, OUTPUT); ///< Onboard LED - Heartbeat every second to confirm code is running
  logToSerials(F(""), true, 0);
  logToSerials(F("Main module starting"), true, 0); ///< Logs to both Arduino and ESP serials, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("EEPROM Version %d"), ModuleSettings->CompatibilityVersion);
  logToSerials(ShortMessage, true, 0);

  if (Debug)
    logToSerials(F("Setting up refresh threads"), true, 0);
  OneSecThread.setInterval(1000);
  OneSecThread.onRun(run1sec);
  FiveSecThread.setInterval(5000);
  FiveSecThread.onRun(run5sec);
  MinuteThread.setInterval(60000);
  MinuteThread.onRun(run1min);

  // Initialize wireless communication with remote Modules
  if (Debug)
    logToSerials(F("Setting up wireless transceiver"), true, 0);
  if (!setupWireless())
    logToSerials(F("Wireless transceiver not detected"), true, 0);

  if (Debug)
    logToSerials(F("Creating Main module"), true, 0);
  Main1 = new MainModule(F("Main1"), &ModuleSettings->Main1, &Wireless); ///< This is the main object representing an entire Grow Box with all components in it. Receives its name and the settings loaded from the EEPROM as parameters
  syncTime(true);                                                        /// Get current time from ESPHome

  wdt_enable(WDTO_8S); ///< Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();   ///< fix watchdog not loading sketch after a reset error on Mega2560
  logToSerials(F("Main module running"), true, 0);
  Main1->runAll(); ///< Run all the loops once to initialize the components and get the first readings
}

void loop()
{
  ThreadControl.run(); ///< Checks if it's time to trigger one of the threads (run1sec(), run5sec(),run1min()..etc)
  readEspSerial();     ///< Checks for incoming serial data from ESPHome and process it
}

// Threads
void run1sec()
{
  wdt_reset(); ///< reset watchdog timeout
  heartBeat(); ///< Blinks built-in led
  Main1->run1sec();
}

void run5sec()
{
  wdt_reset();
  Main1->run5sec();
}

void run1min()
{
  wdt_reset();
  Main1->run1min();
  checkWireless();
  if (timeStatus() == timeNotSet)
    syncTime(false); ///<Ask for the time from ESPHome if not set
  if (SettingsChanged)
  {
    SettingsChanged = false;
    saveSettings(ModuleSettings); ///< Only writes the bytes that changed
  }
}

/**
 * \brief Request current time from ESPHome
 * \param WaitForResponse true: Blocks until the time is set (2 minutes at most), asks again every 10 seconds
 */
void syncTime(bool WaitForResponse)
{
  logToSerials(F("Syncing time"), true, 0);
  if (WaitForResponse)
  {
    unsigned long syncStart = millis();
    unsigned long lastRequest = syncStart;
    const unsigned long TimeSyncTimeout = 30000UL; // 30 sec
    while (timeStatus() != timeSet && millis() - syncStart < TimeSyncTimeout)
    {
      readEspSerial();
      if (millis() - lastRequest >= 5000UL) // retry every 5 sec
      {
        lastRequest = millis();
        logToSerials(F("Syncing time"), true, 0);
      }
      delay(10);
    }
  }
}

/**
  \brief Turns the integrated LED on the Arduino board ON/OFF
*/
void heartBeat()
{
  static bool ledStatus;
  ledStatus = !ledStatus;
  digitalWrite(LED_BUILTIN, ledStatus);
}

/**
 \brief Initialize RF24 wireless transciever
 */
bool setupWireless()
{
  Wireless.begin();
  Wireless.setDataRate(RF24_250KBPS);
  Wireless.setCRCLength(RF24_CRC_16);
  Wireless.setPALevel(RF24_PA_MAX);
  Wireless.setPayloadSize(WirelessPayloadSize);
  Wireless.enableDynamicPayloads();
  Wireless.enableAckPayload();
  Wireless.setRetries(WirelessDelay, WirelessRetry);
  Wireless.stopListening();
  return Wireless.isChipConnected();
}

bool radioHealthy()
{
  return Wireless.isChipConnected() && Wireless.getDataRate() == RF24_250KBPS; // Default after a reset is 2 Mbps
}

void checkWireless() // Called from run1min()
{
  static bool WasOk = true;
  bool Ok = radioHealthy();
  if (!Ok)
  {
    if (WasOk)
      logToSerials(F("Wireless transceiver lost, re-initializing"), true, 0);
    setupWireless();
    Ok = radioHealthy();
    if (Ok)
      logToSerials(F("Wireless transceiver recovered"), true, 0);
  }
  WasOk = Ok;
}

/**
 * \brief Reads the serial input from ESPHome and processes it
 * \details The ESPHome sends commands to the Arduino over the serial connection in the format:
 *          CMD:<command>:<value>     Value is optional, can be empty. Example: CMD:Lt1_B:75  (Lt1_B is the command, 75 is the value)
 *          CMD:<command>             Example: CMD:Lt1_On  (Lt1_On is the command, no value is passed)
 *          TIME:<year>:<month>:<day>:<hour>:<minute>:<second>   Response "Time synced" passed back to ESPHome
 */
void readEspSerial()
{
  static char lineBuf[ShortMessageLength];
  static size_t idx = 0;
  static bool overflow = false;
  size_t processed = 0;
  const size_t maxBytesPerCall = 64;

  while (ArduinoSerial.available() > 0 && processed < maxBytesPerCall)
  {
    processed++;
    uint8_t raw = static_cast<uint8_t>(ArduinoSerial.read());
    char c = static_cast<char>(raw);
    if (c == '\r') // Ignore carriage returns.
      continue;
    if (c == '\n') // End of message.
    {
      if (overflow)
      {
        overflow = false;
        idx = 0;
        lineBuf[0] = '\0';
        continue;
      }
      lineBuf[idx] = '\0';
      idx = 0;

      // Trim trailing spaces.
      size_t len = strlen(lineBuf);
      while (len > 0 && lineBuf[len - 1] == ' ')
      {
        lineBuf[--len] = '\0';
      }
      if (len == 0) // Ignore empty lines.
        continue;
      if (strncmp(lineBuf, "TIME:", 5) == 0) // TIME synchronization.
      {
        int T[6]; // year, month, day, hour, minute, second
        if (parseTimeCommand(lineBuf, T))
        {
          int yr = T[0], mo = T[1], dy = T[2], hr = T[3], mn = T[4], sc = T[5];
          if (yr >= 2020 &&
              mo >= 1 && mo <= 12 &&
              dy >= 1 && dy <= 31 &&
              hr >= 0 && hr < 24 &&
              mn >= 0 && mn < 60 &&
              sc >= 0 && sc < 60)
          {
            if (timeStatus() == timeNotSet)
            {
              logToSerials(F("Time synced"), true, 0); /// Let ESPHome know that the time has been synced
            }
            setTime(hr, mn, sc, dy, mo, yr);
          }
        }
        continue;
      }
      if (strncmp(lineBuf, "CMD:", 4) != 0) // ONLY accept CMD: messages from ESPHome.
      {
        continue; // DROP any non-CMD messages
      }
      char *cmdName = lineBuf + 4;
      if (*cmdName == '\0') // Empty command protection.
        continue;
      char *colon = strchr(cmdName, ':'); // Find command/value separator.
      if (colon != nullptr)
      {
        *colon = '\0';
        char *cmdVal = colon + 1;
        if (*cmdName == '\0')
          continue;
        Main1->commandEventTrigger(cmdName, cmdVal); // If data was passed along command, like Lt1_B:75
        SettingsChanged = true;
      }
      else
      {
        char emptyVal[1] = "";
        Main1->commandEventTrigger(cmdName, emptyVal); // No data passed, just a command like Lt1_On
        SettingsChanged = true;
      }
      continue;
    }
    if (overflow) // Discard the remainder of an oversized message.
      continue;
    if (raw >= 32 && raw <= 126) // Accept printable ASCII only.
    {
      if (idx < sizeof(lineBuf) - 1)
      {
        lineBuf[idx++] = c;
      }
      else
      {
        overflow = true;
        idx = 0;
      }
    }
    else // Invalid control character: discard the rest of this line, not just the partial text
    {
      overflow = true; // The '\n' handler above clears this flag and resets the buffer
      idx = 0;
      lineBuf[0] = '\0';
    }
  }
}

/**
  \brief Called when a button is pressed.
  \param Button - ID of the button HTML element

 void buttonCallback(char *Button)
{
  logToSerials(F("ESP button:"), false, 0);
  if (strcmp_P(Button, (PGM_P)F("RestoreDef")) == 0)
  {
    restoreDefaults();
  }
  else
  {
    Main1->commandEventTrigger(Button, NULL);
  }
  saveSettings(ModuleSettings);
}
  */