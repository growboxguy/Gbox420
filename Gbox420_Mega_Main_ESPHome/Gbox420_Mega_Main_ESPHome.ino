/*! \file
 *  \brief     Main module for Mega2560 - Grow tent monitoring and controlling sketch.
 *  \details   To change the default pin layout / startup settings navigate to: Settings.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 *
 */

#include "Arduino.h"
#include <TimeLib.h>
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
char LongMessage[MaxLongTextLength] = "";   ///< Temp storage for assembling long messages (REST API, MQTT reporting, Serial reporting,..etc)
char ShortMessage[MaxShortTextLength] = ""; ///< Temp storage for assembling short text messages (Log entries, Error messages,..etc)
char CurrentTime[MaxWordLength] = "";       ///< Buffer for storing current time in text format

// Component initialization
HardwareSerial &ArduinoSerial = Serial; ///< Reference to the Arduino Serial output : Mega 2560 Rev3	Serial:0(RX) 1(TX) also showed on USB, Serial1:19(RX1) 18(TX1), Serial2:17(RX2), 16(TX2), Serial4:15(RX3) 14(TX3)
Settings *ModuleSettings;               ///< This object will store the settings loaded from the EEPROM. Persistent between reboots.
bool &Debug = *new bool;                ///< True - Turns on extra debug messages on the Serial Output
bool &Metric = *new bool;               ///< True - Use metric units, False - Use imperial units
MainModule *Main1;                      ///< Represents a Grow Box with all components (Lights, DHT sensors, Power sensor, Aero/Hempy/Reservoir wireless modules,..etc)

RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< Wireless communication with Modules over nRF24L01+

// Thread initialization
Thread OneSecThread = Thread();                                                        ///< Thread that triggers every second to run the run1sec() function
Thread FiveSecThread = Thread();                                                       //< Thread that triggers every 5 seconds to run the run5sec() function
Thread MinuteThread = Thread();                                                        //< Thread that triggers every minute to run the run1min() function
StaticThreadController<3> ThreadControl(&OneSecThread, &FiveSecThread, &MinuteThread); ///< Controller for managing the three threads above

void setup()
{                               ///< Setup code, runs once:
  ArduinoSerial.begin(115200);  ///< Match ESPHome UART baud rate (57600 or 115200 on both sides)
  pinMode(LED_BUILTIN, OUTPUT); ///< Onboard LED - Heartbeat every second to confirm code is running
  logToSerials(F(""), true, 0);
  logToSerials(F("Main module starting"), true, 0); ///< Logs to both Arduino and ESP serials, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3


  // Loading settings from EEPROM
  ModuleSettings = loadSettings();  ///< Load settings from EEPROM. If the EEPROM is empty it will be initialized with default settings defined in Settings.h and then loaded to the ModuleSettings object. The settings are stored in a struct format and include all the default values for the different modules (MainModule, AeroModule, HempyModule,..etc) as well as the pin layout for the different components (DHT sensors, Relays,..etc)
  Debug = &ModuleSettings->Debug;   ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
  Metric = &ModuleSettings->Metric; ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch

  logToSerials(F("Setting up refresh threads"), true, 0);
  OneSecThread.setInterval(1000);
  OneSecThread.onRun(run1sec);
  FiveSecThread.setInterval(5000);
  FiveSecThread.onRun(run5sec);
  MinuteThread.setInterval(60000);
  MinuteThread.onRun(run1min);

  // Initialize wireless communication with remote Modules
  logToSerials(F("Setting up wireless transceiver"), true, 0);
  Wireless.begin();                                  ///< Initialize the nRF24L01+ wireless chip for talking to Modules
  Wireless.setDataRate(RF24_250KBPS);                ///< Set the speed to slow - has longer range + No need for faster transmission, Other options: RF24_2MBPS, RF24_1MBPS
  Wireless.setCRCLength(RF24_CRC_16);                ///< RF24_CRC_8 for 8-bit or RF24_CRC_16 for 16-bit
  Wireless.setPALevel(RF24_PA_MAX);                  ///< RF24_PA_MIN=-18dBm, RF24_PA_LOW=-12dBm, RF24_PA_HIGH=-6dBm, and RF24_PA_MAX=0dBm.
  Wireless.setPayloadSize(WirelessPayloadSize);      ///< The number of bytes in the payload. This implementation uses a fixed payload size for all transmissions
  Wireless.enableDynamicPayloads();                  ///< Required for ACK messages
  Wireless.enableAckPayload();                       ///< When sending a wireless package, expect a response confirming the package was received in a custom Acknowledgement package
  Wireless.setRetries(WirelessDelay, WirelessRetry); ///< Defined in Settings.h. How many retries before giving up sending a single package and How long to wait between each retry
  Wireless.stopListening();

  // Create the Module objects
  logToSerials(F("Creating Main module"), true, 0);
  Main1 = new MainModule(F("Main1"), &ModuleSettings->Main1, &Wireless); ///< This is the main object representing an entire Grow Box with all components in it. Receives its name and the settings loaded from the EEPROM as parameters
  logToSerials(F("Syncing time"), true, 0);
  unsigned long syncStart = millis();
  while (timeStatus() != timeSet && (millis() - syncStart) < 10000)
  {
    readEspSerial();
    delay(10);
  }
  
  wdt_enable(WDTO_8S);                                                   ///< Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();                                                     ///< fix watchdog not loading sketch after a reset error on Mega2560
  logToSerials(F("Starting loops:"), true, 0);
  runAll(); ///< Run all the loops once to initialize the components and get the first readings
}

void loop()
{
  ThreadControl.run(); ///< loop only checks if it's time to trigger one of the threads (run1sec(), run5sec(),run1min()..etc)
  readEspSerial();     ///< Check for incoming serial data from ESPHome and process it
}

// Threads

void runAll()
{
  run1min();
  wdt_reset();
  run1sec();
  wdt_reset();
  run5sec();
  wdt_reset();
}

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
  if (Debug)
  {
    getFormattedTime(true);
    getFreeMemory();
  }
}

void run1min()
{
  wdt_reset();
  Main1->run1min();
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

void readEspSerial()
{
  static char lineBuf[MaxShortTextLength]; ///< Accumulates one incoming line from ESPHome
  static size_t idx = 0;                   ///< Current write index inside `lineBuf`
  static bool overflow = false;            ///< True while discarding an overlong line until `\n`

  size_t processed = 0; ///< Bytes handled in this call
  const size_t maxBytesPerCall = 64;

  while (ArduinoSerial.available() > 0 && processed < maxBytesPerCall)
  {
    processed++;
    uint8_t raw = static_cast<uint8_t>(ArduinoSerial.read()); ///< Raw byte from `ArduinoSerial`
    char c = static_cast<char>(raw);                          ///< Character view of incoming byte

    if (c == '\r')
    {
      continue; ///< Ignore carriage return; wait for `\n`
    }

    if (c == '\n')
    {
      if (overflow)
      {
        overflow = false;
        idx = 0;
        lineBuf[0] = '\0';
        snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: <overlong line> -> Dropped"));
        logToSerials(LongMessage, true, 0);
        continue; ///< Finish discarding overlong line
      }

      lineBuf[idx] = '\0'; ///< Terminate complete line
      idx = 0;             ///< Reset buffer index for next line

      while (lineBuf[0] != '\0') ///< Trim trailing spaces
      {
        size_t len = 0;
        while (lineBuf[len] != '\0')
          len++;
        if (len > 0 && lineBuf[len - 1] == ' ')
        {
          lineBuf[len - 1] = '\0';
        }
        else
        {
          break;
        }
      }

      if (lineBuf[0] == '\0' || lineBuf[0] == '{' || lineBuf[0] == '[' ||
          lineBuf[0] == '/' || (lineBuf[0] >= '0' && lineBuf[0] <= '9'))
      {
        snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s\" -> Dropped"), lineBuf);
        logToSerials(LongMessage, true, 0);
        continue; ///< Ignore empty lines, JSON, log text, and date/path fragments
      }

      int yr, mo, dy, hr, mn, sc;
      if (sscanf(lineBuf, "TIME:%d:%d:%d:%d:%d:%d", &yr, &mo, &dy, &hr, &mn, &sc) == 6)
      {
        if (yr >= 2020 && mo >= 1 && mo <= 12 && dy >= 1 && dy <= 31 &&
            hr >= 0 && hr < 24 && mn >= 0 && mn < 60 && sc >= 0 && sc < 60)
        {
          setTime(hr, mn, sc, dy, mo, yr); ///< Sync `TimeLib` clock
          snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s\" -> Time"), lineBuf);
          logToSerials(LongMessage, true, 0);
        }
        else
        {
          snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s\" -> Dropped"), lineBuf);
          logToSerials(LongMessage, true, 0);
        }
        continue;
      }

      char *colon = lineBuf;
      while (*colon != '\0' && *colon != ':')
        colon++;

      if (Main1 != nullptr)
      {
        if (*colon == ':')
        {
          *colon = '\0';
          char *cmdName = lineBuf;
          char *cmdVal = colon + 1;
          snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s:%s\" -> Command"), cmdName, cmdVal);
          logToSerials(LongMessage, true, 0);
          Main1->commandEventTrigger(cmdName, cmdVal);
        }
        else
        {
          char emptyVal[1] = "";
          snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s\" -> Command"), lineBuf);
          logToSerials(LongMessage, true, 0);
          Main1->commandEventTrigger(lineBuf, emptyVal);
        }
      }
      else
      {
        snprintf_P(LongMessage, MaxLongTextLength, PSTR("ESPHome: \"%s\" -> Dropped"), lineBuf);
        logToSerials(LongMessage, true, 0);
      }
    }
    else if (overflow)
    {
      continue; ///< Keep dropping bytes until `\n`
    }
    else if (raw >= 32 && raw <= 126)
    {
      if (idx < MaxShortTextLength - 1)
      {
        lineBuf[idx++] = c; ///< Append printable ASCII character
      }
      else
      {
        overflow = true; ///< Line exceeded buffer; drop remainder until `\n`
        idx = 0;
      }
    }
    else
    {
      idx = 0; ///< Reset partial buffer on control/noise byte
    }
  }
}

///< Time

char *getFormattedTime(bool PrintToSerials)
{
  time_t Now = now(); // Get the current time and date from the TimeLib library
  snprintf_P(CurrentTime, MaxWordLength, PSTR("%04d/%02d/%02d-%02d:%02d:%02d"),
             year(Now), month(Now), day(Now), hour(Now), minute(Now), second(Now));

  if (PrintToSerials)
  {
    logToSerials(CurrentTime, true, 0);
  }
  return CurrentTime;
}

/*
void mqttReceived(void *response)
{
  static uint8_t MqttSubTopicLength = strlen(MqttSubTopic) - 1; // Get length of the command topic
  static char command[MaxShortTextLength];
  static char data[MaxShortTextLength];
  ELClientResponse *res = (ELClientResponse *)response;
  String mqttTopic = (*res).popString();
  String mqttData = (*res).popString();
  logToSerials(F("MQTT"), false, 0);
  logToSerials(&mqttTopic, false, 1);
  mqttTopic.remove(0, MqttSubTopicLength); // Cut the known command topic from the arrived topic
  mqttTopic.toCharArray(command, MaxShortTextLength);
  mqttData.toCharArray(data, MaxShortTextLength);
  Main1->commandEventTrigger(command, data);
  Main1->reportToMqttTrigger(true); // send out a fresh report
}

static bool SyncInProgress = false; ///< True if an time sync is in progress
 */
/**
  \brief Non-blocking NTP time check over ESP-link for TimeLib setSyncProvider()
  \details Guards repeated now() calls during an unsynced outage; uses real NTP time when available and seeds ESP uptime only if unset
*/
/* time_t getNtpTime()
{
  static uint32_t LastAttemptMs = 0;           ///< Timestamp of last ESPCmd.GetTime() call (ms)
  const uint32_t MinRetryGapMs = 5000UL;       ///< Minimum gap between ESPCmd.GetTime() calls (ms)
  const uint32_t MinValidEpoch = 1797180000UL; ///< Threshold separating real epoch time from ESP uptime seconds

  if (SyncInProgress) ///< Prevent re-entry while a query is active
  {
    return 0; ///< Tell TimeLib no new timestamp is ready yet
  }

  if (LastAttemptMs != 0 && (millis() - LastAttemptMs) < MinRetryGapMs) ///< Skip blocking WaitReturn() during cooldown
  {
    return 0; ///< Return immediately so loop() and ESPLink.Process() stay fast
  }

  SyncInProgress = true;    ///< Mark query as in progress
  LastAttemptMs = millis(); ///< Record attempt time before calling ESPCmd.GetTime()

  uint32_t NTPResponse = ESPCmd.GetTime(); ///< Query ESP-link for epoch time or ESP uptime seconds

  SyncInProgress = false; ///< Clear in-progress flag

  if (NTPResponse > MinValidEpoch) ///< Valid NTP epoch timestamp received
  {
    setSyncInterval(86400);                       ///< Sync once per day once real NTP time is set
    logToSerials(F("NTP synchronized"), true, 3); ///< Log successful NTP lock
    return (time_t)NTPResponse;                   ///< Set system clock to real epoch time
  }

  setSyncInterval(30); ///< Retry every 30sec until real NTP time is available

  if (timeStatus() == timeNotSet && NTPResponse > 0) ///< Seed initial clock from ESP uptime if unset
  {
    return (time_t)NTPResponse; ///< Temporary uptime clock; updates once real NTP arrives
  }

  return 0; ///< Keep existing clock unchanged
} */

/**
  \brief Called when a button is pressed.
  \param Button - ID of the button HTML element
*/
/* void buttonCallback(char *Button)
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

/**
  \brief Called when a field on the website is submitted
  \param Field - Name of the input HTML element
*/
/* void fieldCallback(char *Field)
{ ///< Called when any field on the website is updated.
  logToSerials(F("ESP field:"), false, 0);
  Main1->commandEventTrigger(Field, //WebServer.getArgString());
  saveSettings(ModuleSettings);
}

/**
  \brief Called when the /Settings.html website is loading on the ESP-link webserver
*/
/* void settingsLoadCallback(__attribute__((unused)) char *Url)
{
  Main1->settingsEvent_Load(Url); // Runs through all components that are subscribed to this event
}

/**
  \brief Called when the /Settings.html website is refreshing on the ESP-link webserver
*/
/* void settingsRefreshCallback(__attribute__((unused)) char *Url)
{
  Main1->settingsEvent_Refresh(Url);
}

/**
  \brief Called when a button is pressed on the /Settings.html web page.
  \param Button - ID of the button HTML element
*/
/* void settingsButtonCallback(char *Button)
{
  if (Debug)
  {
    logToSerials(F("Settings button:"), false, 0);
    logToSerials(&Button, true, 1);
  }
  if (strcmp_P(Button, (PGM_P)F("RestoreDef")) == 0)
  {
    restoreDefaults();
  }
  else
  {
    Main1->settingsEvent_Command(Button, NULL);
  }
  saveSettings(ModuleSettings);
}

/**
  \brief Called when a field on the /Settings.html website is submitted
  \param Field - Name of the input HTML element
*/
/* void settingsFieldCallback(char *Field)
{
  if (Debug)
  {
    logToSerials(F("Settings field:"), false, 0);
    logToSerials(&Field, true, 1);
  }
  Main1->settingsEvent_Command(Field, //WebServer.getArgString());
  saveSettings(ModuleSettings);
}
*/
