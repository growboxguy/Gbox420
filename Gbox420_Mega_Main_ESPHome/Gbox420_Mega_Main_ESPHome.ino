/*! \file
 *  \brief     Grow tent monitoring and controlling sketch.
 *  \details   Main module for Mega2560 + ESP8266 running ESPHome, communicating over Serial0 (RX/TX).
 *             To change the default pin layout / startup settings navigate to: Settings.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 *
 *  \todo Alerts
 *  \todo Sketch.yaml point to guide for documentation
 *  \todo SerialReport parameters for RF24
 */

#include "Arduino.h"                        // Arduino core library
#include <TimeLib.h>                        // Keeping track of time
#include <avr/wdt.h>                        // Watchdog timer for detecting a crash and automatically resetting the board
#include <avr/boot.h>                       // Watchdog timer related bug fix
#include <Thread.h>                         // Logic threading for function timing
#include <StaticThreadController.h>         // Grouping multiple threads
#include "SerialLog.h"                      // Logging to Serial and the ESPHome UART
#include "Settings.h"                       // EEPROM settings management
#include "src/Modules_Web/MainModule_Web.h" // Main box features and ESPHome command interface
#include <SPI.h>                            // Hardware SPI communication
#include <RF24.h>                           // nRF24L01 wireless radio driver - https://github.com/maniacbug/RF24

// Global variable initialization
char LongMessage[LongMessageLength] = "";   ///< Temp storage for assembling long messages for Serial reporting
char ShortMessage[ShortMessageLength] = ""; ///< Temp storage for assembling short text messages (Log entries, Error messages,..etc)

// Component initialization
HardwareSerial &ArduinoSerial = Serial;    ///< Reference to the Arduino Serial output. Mega 2560 Rev3: Serial0 = 0(RX) 1(TX), also shown on USB. Serial1 = 19(RX1) 18(TX1), Serial2 = 17(RX2) 16(TX2), Serial3 = 15(RX3) 14(TX3)
MainModule *Main1;                         ///< Represents a Grow Box with all components (Lights, DHT sensors, Power sensor, Aero/Hempy/Reservoir wireless modules,..etc). Created in setup()
Settings *ModuleSettings = loadSettings(); ///< Loads the settings from the EEPROM before setup() runs. If the EEPROM is empty it is initialized with the defaults from Settings.h
bool &Debug = ModuleSettings->Debug;       ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
bool &Metric = ModuleSettings->Metric;     ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch
static bool SettingsChanged = false;       ///< Set after a command, saved to EEPROM within a minute

RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< Wireless communication with Modules over nRF24L01+

// Thread initialization
Thread OneSecThread = Thread();                                                        ///< Thread that triggers every second to run the run1sec() function
Thread FiveSecThread = Thread();                                                       ///< Thread that triggers every 5 seconds to run the run5sec() function
Thread MinuteThread = Thread();                                                        ///< Thread that triggers every minute to run the run1min() function
StaticThreadController<3> ThreadControl(&OneSecThread, &FiveSecThread, &MinuteThread); ///< Controller for managing the three threads above

/**
 * \brief Arduino setup function: runs once after power-up or reset
 * \details Order of operations:
 *  -# Clears the reset flags and disables the watchdog, so a watchdog left running by a previous reset cannot restart the sketch during setup
 *  -# Starts the Serial port used by the ESPHome link (115200 baud, must match the ESPHome UART configuration)
 *  -# Sets up the 1 second, 5 second and 1 minute refresh threads
 *  -# Initializes the nRF24L01+ wireless transceiver
 *  -# Creates the Main module with all of its components
 *  -# Asks ESPHome for the current time and waits for the answer (30 seconds at most)
 *  -# Enables the 8 second watchdog and runs every refresh function once to get the first readings
 *
 * \see setupWireless()
 * \see syncTime()
 */
void setup()
{
  MCUSR = 0;                    // Clear MCU Status Register
  wdt_disable();                // Disable watchdog
  ArduinoSerial.begin(115200);  // Match ESPHome UART baud rate (115200 on both sides)
  pinMode(LED_BUILTIN, OUTPUT); // Onboard LED - Heartbeat every second to confirm code is running
  logToSerials(F(""), true, 0);
  logToSerials(F("Main module starting"), true, 0); // Logs to both Arduino and ESP serials, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3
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
  Main1 = new MainModule(F("Main1"), &ModuleSettings->Main1, &Wireless); // This is the main object representing an entire Grow Box with all components in it. Receives its name and the settings loaded from the EEPROM as parameters
  syncTime(true);                                                        // Get current time from ESPHome

  wdt_enable(WDTO_8S); // Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();   // Fix watchdog not loading sketch after a reset error on Mega2560
  logToSerials(F("Main module running"), true, 0);
  Main1->runAll(); // Run all the loops once to initialize the components and get the first readings
}

/**
 * \brief Arduino main loop: runs continuously after setup()
 * \details Checks if one of the refresh threads is due and processes the incoming serial data from ESPHome.
 *          Keep everything in here non-blocking: a long delay would postpone the serial processing.
 *
 * \see run1sec()
 * \see run5sec()
 * \see run1min()
 * \see readEspSerial()
 */
void loop()
{
  ThreadControl.run(); // Checks if it's time to trigger one of the threads (run1sec(), run5sec(),run1min()..etc)
  readEspSerial();     // Checks for incoming serial data from ESPHome and process it
}

// Threads

/**
 * \brief Thread function, runs every second
 * \details Resets the watchdog, blinks the built-in LED and runs the 1 second refresh of every component in the Main module
 *
 * \see Module::run1sec()
 */
void run1sec()
{
  wdt_reset(); // Reset watchdog timeout
  heartBeat(); // Blinks built-in led
  Main1->run1sec();
}

/**
 * \brief Thread function, runs every 5 seconds
 * \details Resets the watchdog and runs the 5 second refresh of every component in the Main module
 *          (sensor readings, wireless exchange with the remote modules, reporting to ESPHome)
 *
 * \see Module::run5sec()
 */
void run5sec()
{
  wdt_reset();
  Main1->run5sec();
}

/**
 * \brief Thread function, runs every minute
 * \details Resets the watchdog, runs the 1 minute refresh of every component in the Main module,
 *          checks the wireless transceiver, asks ESPHome for the time if the clock is still not set
 *          and saves the settings to the EEPROM if a command changed them.
 *
 * \see Module::run1min()
 * \see checkWireless()
 * \see syncTime()
 */
void run1min()
{
  wdt_reset();
  Main1->run1min();
  checkWireless();
  if (timeStatus() == timeNotSet)
    syncTime(false); // Ask for the time from ESPHome if not set
  if (SettingsChanged)
  {
    SettingsChanged = false;
    saveSettings(ModuleSettings); // Only writes the bytes that changed
  }
}

/**
 * \brief Request the current time from ESPHome
 * \details Logs "Syncing time", which ESPHome answers with a TIME: message. The answer is processed by readEspSerial().
 * \param WaitForResponse true: Blocks until the time is set (30 seconds at most) and asks again every 5 seconds.
 *                        false: Only sends the request and returns right away.
 *
 * \see readEspSerial()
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
 * \brief Turns the integrated LED on the Arduino board ON/OFF
 * \details Toggles the LED every time it is called. Called every second from run1sec(), a blinking LED confirms that the sketch is running.
 */
void heartBeat()
{
  static bool ledStatus;
  ledStatus = !ledStatus;
  digitalWrite(LED_BUILTIN, ledStatus);
}

/**
 * \brief Initialize the RF24 wireless transceiver
 * \details Configures the nRF24L01+ chip as the transmitter of the Main module: 250 kbps data rate, 16 bit CRC, maximum power,
 *          dynamic payloads with acknowledgement payloads, and the retry settings from Settings.h.
 *          Can be called again to re-initialize the chip.
 * \return true if the chip answers on the SPI bus, false if it is not detected
 *
 * \see checkWireless()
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

/**
 * \brief Checks if the wireless transceiver is present and still configured
 * \details After a power glitch the chip falls back to its default 2 Mbps data rate, so a changed data rate also means the chip was reset.
 * \return true if the chip answers on the SPI bus and still uses 250 kbps
 */
bool radioHealthy()
{
  return Wireless.isChipConnected() && Wireless.getDataRate() == RF24_250KBPS; // Default after a reset is 2 Mbps
}

/**
 * \brief Re-initializes the wireless transceiver if it stopped responding or lost its settings
 * \details Called every minute from run1min(). Logs a message when the chip is lost, and another one when it recovers.
 *
 * \see radioHealthy()
 * \see setupWireless()
 */
void checkWireless()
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
 * \details ESPHome sends one message per line over the serial connection. Supported messages:
 *
 * \verbatim
 * CMD:<command>:<value>                                Value is optional, can be empty. Example: CMD:Lt1_B:75 (Lt1_B is the command, 75 is the value)
 * CMD:<command>                                        Example: CMD:Lt1_On (Lt1_On is the command, no value is passed)
 * TIME:<year>:<month>:<day>:<hour>:<minute>:<second>   Sets the clock. The first time it succeeds "Time synced" is logged back to ESPHome
 * \endverbatim
 *
 * Rules:
 *  - At most 64 bytes are read per call, so the main loop is never blocked for long
 *  - Only printable ASCII characters are accepted. A line that is too long (longer than ShortMessageLength) or contains any other control character is dropped completely
 *  - Carriage returns, trailing spaces and empty lines are ignored
 *  - TIME: messages are validated (year 2020 or later, valid month, day, hour, minute, second) before the clock is set
 *  - Every CMD: message is passed to the Main module and marks the settings as changed, so they are saved to the EEPROM within a minute
 *  - Any other message is dropped
 *
 * \see Module_Web::commandEventTrigger()
 * \see parseTimeCommand()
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
              logToSerials(F("Time synced"), true, 0); // Let ESPHome know that the time has been synced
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
        if (Main1->commandEventTrigger(cmdName, cmdVal)) // If data was passed along command, like Lt1_B:75
        {
          SettingsChanged = true;
        }
      }
      else
      {
        char emptyVal[1] = "";
        if (Main1->commandEventTrigger(cmdName, emptyVal)) // No data passed, just a command like Lt1_On
        {
          SettingsChanged = true;
        }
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

/*
  Unused, kept for reference: handler for a button press on the old web interface.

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