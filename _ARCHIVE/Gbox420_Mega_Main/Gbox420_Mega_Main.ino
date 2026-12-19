/*! \file
 *  \brief     Main module for Mega2560 - Grow tent monitoring and controlling sketch.
 *  \details   To change the default pin layout / startup settings navigate to: Settings.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 *
 */

#include "Arduino.h"
#include <avr/wdt.h>                        // Watchdog timer for detecting a crash and automatically resetting the board
#include <avr/boot.h>                       // Watchdog timer related bug fix
#include <printf.h>                         // Printing the wireless status message from nRF24L01
#include "ELClient.h"                       // ESP-link
#include "ELClientWebServer.h"              // ESP-link - WebServer API
#include "ELClientCmd.h"                    // ESP-link - Get current time from the internet using NTP
#include "ELClientRest.h"                   // ESP-link - REST API
#include "ELClientMqtt.h"                   // ESP-link MQTT protocol for IoT messaging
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
HardwareSerial &ArduinoSerial = Serial;      ///< Reference to the Arduino Serial output : Mega 2560 Rev3	Serial:0(RX) 1(TX) also showed on USB, Serial1:19(RX1) 18(TX1), Serial2:17(RX2), 16(TX2), Serial4:15(RX3) 14(TX3)
HardwareSerial &ESPSerial = Serial3;         ///< Reference to the ESP Link Serial output : Mega 2560 Rev3	Serial:0(RX) 1(TX), Serial1:19(RX1) 18(TX1), Serial2:17(RX2), 16(TX2), Serial4:15(RX3) 14(TX3)
ELClient ESPLink(&ESPSerial);                ///< ESP-link. Both SLIP and debug messages are sent to ESP over the ESP Serial link
ELClientWebServer WebServer(&ESPLink);       ///< ESP-link - WebServer API
ELClientCmd ESPCmd(&ESPLink);                ///< ESP-link - Helps getting the current time from the internet using NTP
ELClientRest PushingBoxRestAPI(&ESPLink);    ///< ESP-link - REST API for PushingBox
ELClientRest HomeAssistantRestAPI(&ESPLink); ///< ESP-link - REST API for HomeAssistant
ELClientMqtt MqttAPI(&ESPLink);              ///< ESP-link - MQTT protocol for sending and receiving messages
Settings *ModuleSettings;                    ///< This object will store the settings loaded from the EEPROM. Persistent between reboots.
bool &Debug = *new bool;                     ///< True - Turns on extra debug messages on the Serial Output
bool &Metric = *new bool;                    ///< True - Use metric units, False - Use imperial units
bool MqttConnected = false;                  ///< Track the connection state to the MQTT broker configured on the ESP-link's REST/MQTT tab
bool EspSynced = false;                      ///< Track the synchronization state with ESP-link
MainModule *Main1;                           ///< Represents a Grow Box with all components (Lights, DHT sensors, Power sensor, Aero/Hempy/Reservoir wireless modules,..etc)

RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< Wireless communication with Modules over nRF24L01+

// Thread initialization
Thread OneSecThread = Thread();                                                        ///< Thread that triggers every second to run the run1sec() function
Thread FiveSecThread = Thread();                                                       //< Thread that triggers every 5 seconds to run the run5sec() function
Thread MinuteThread = Thread();                                                        //< Thread that triggers every minute to run the run1min() function
StaticThreadController<3> ThreadControl(&OneSecThread, &FiveSecThread, &MinuteThread); ///< Controller for managing the three threads above

void setup()
{                               ///< Setup code, runs once:
  ArduinoSerial.begin(115200);  ///< 2560mega console output
  ESPSerial.begin(115200);      ///< ESP WiFi console output
  pinMode(LED_BUILTIN, OUTPUT); ///< Onboard LED - Heartbeat every second to confirm code is running
  printf_begin();               ///< Needed to print wireless status to Serial
  delay(3000);
  logToSerials(F(""), true, 0);                         ///< New line
  logToSerials(F("Main module initializing"), true, 0); ///< Logs to both Arduino and ESP serials, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3

  // Loading settings from EEPROM
  logToSerials(F("Loading settings"), true, 0);
  ModuleSettings = loadSettings();  ///< Load settings from EEPROM. If the EEPROM is empty it will be initialized with default settings defined in Settings.h and then loaded to the ModuleSettings object. The settings are stored in a struct format and include all the default values for the different modules (MainModule, AeroModule, HempyModule,..etc) as well as the pin layout for the different components (DHT sensors, Relays,..etc)
  Debug = ModuleSettings->Debug;    ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
  Metric = &ModuleSettings->Metric; ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch

  logToSerials(F("Setting up ESP-link connection"), true, 0);
  checkESPState();
  // Threads - Setting up how often threads should be triggered and what functions to call when the trigger fires
  logToSerials(F("Setting up refresh threads"), false, 0);
  OneSecThread.setInterval(1000);
  OneSecThread.onRun(run1sec);
  FiveSecThread.setInterval(5000);
  FiveSecThread.onRun(run5sec);
  MinuteThread.setInterval(60000);
  MinuteThread.onRun(run1min);
  logToSerials(F("done"), true, 3);

  // Initialize wireless communication with remote Modules
  logToSerials(F("Setting up wireless transceiver"), false, 0);
  Wireless.begin();                                  ///< Initialize the nRF24L01+ wireless chip for talking to Modules
  Wireless.setDataRate(RF24_250KBPS);                ///< Set the speed to slow - has longer range + No need for faster transmission, Other options: RF24_2MBPS, RF24_1MBPS
  Wireless.setCRCLength(RF24_CRC_16);                ///< RF24_CRC_8 for 8-bit or RF24_CRC_16 for 16-bit
  Wireless.setPALevel(RF24_PA_MAX);                  ///< RF24_PA_MIN=-18dBm, RF24_PA_LOW=-12dBm, RF24_PA_HIGH=-6dBm, and RF24_PA_MAX=0dBm.
  Wireless.setPayloadSize(WirelessPayloadSize);      ///< The number of bytes in the payload. This implementation uses a fixed payload size for all transmissions
  Wireless.enableDynamicPayloads();                  ///< Required for ACK messages
  Wireless.enableAckPayload();                       ///< When sending a wireless package, expect a response confirming the package was received in a custom Acknowledgement package
  Wireless.setRetries(WirelessDelay, WirelessRetry); ///< Defined in Settings.h. How many retries before giving up sending a single package and How long to wait between each retry
  Wireless.stopListening();
  logToSerials(F("done"), true, 3);

  // Create the Module objects
  logToSerials(F("Creating Main module"), true, 0);
  Main1 = new MainModule(F("Main1"), &ModuleSettings->Main1, &Wireless); ///< This is the main object representing an entire Grow Box with all components in it. Receives its name and the settings loaded from the EEPROM as parameters

  //   sendEmailAlert(F("Grow%20box%20(re)started"));

  wdt_enable(WDTO_8S); ///< Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();   ///< fix watchdog not loading sketch after a reset error on Mega2560
  logToSerials(F("Setup ready, starting loops:"), true, 0);
}

void loop()
{
  ThreadControl.run(); ///< loop only checks if it's time to trigger one of the threads (run1sec(), run5sec(),run1min()..etc)
  ESPLink.Process();   ///< Drain incoming SLIP frames from ESP-link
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
  getWirelessStatus();
  checkESPState();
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

// Website related functions

void checkESPState()
{
  if (!EspSynced)
  {
    logToSerials(F("(re)Connecting ESP-link"), true, 0);
    if (ESPLink.Sync())
    {
      ESPLink.resetCb = &resetWebServer; ///< Callback subscription: What to do when WiFi reconnects
      setSyncProvider(getNtpTime);       ///< Set the function for updating time from NTP server
      setupLinkHandlers();
      if ((ModuleSettings->Main1).ReportToMqtt)
      {
        setupMqtt(); // MQTT message relay setup. Logs "ConnectedCB is XXXX" to serial if successful
      }
      EspSynced = true;
    }
    else
    {
      logToSerials(F("ESP-link failed"), true, 1);
    }
  }
}

/**
  \brief (re-)Initialize the ESP-link connection
*/
void resetWebServer()
{
  EspSynced = false; // triggers resync on next run1min()
}

void setupLinkHandlers()
{
  logToSerials(F("PushingBox RestAPI"), false, 1);
  if (PushingBoxRestAPI.begin("api.pushingbox.com") == 0)
  {
    logToSerials(F("ready"), true, 1);
  }
  else
  {
    logToSerials(F("failed"), true, 1);
  }
  /*
 if (HomeAssistantRestAPI.begin(HomeAssistantServerIP, HomeAssistantServerPort, true) == 0) ///< Pre-setup RestAPI with Home Assistant (Not actual connection)
 {
   HomeAssistantRestAPI.setContentType("application/json");
   HomeAssistantRestAPI.setHeader(HomeAssistantServerToken);

   logToSerials(F("HomeAssistant RestAPI ready"), true, 2);
 }
 else
   logToSerials(F("HomeAssistant RestAPI failed"), true, 2); ///< If begin returns a negative number the initialization failed
 */

  WebServer.setup();
  URLHandler *GrowBoxHandler = WebServer.createURLHandler("/Main.html.json"); ///< setup handling request from GrowBox.html
  GrowBoxHandler->loadCb.attach(&loadCallback);                               ///< GrowBox tab - Called then the website loads initially
  GrowBoxHandler->refreshCb.attach(&refreshCallback);                         ///< GrowBox tab - Called periodically to refresh website content
  GrowBoxHandler->buttonCb.attach(&buttonCallback);                           ///< GrowBox tab - Called when a button is pressed on the website
  GrowBoxHandler->setFieldCb.attach(&fieldCallback);                          ///< GrowBox tab - Called when a field is changed on the website

  URLHandler *SettingsHandler = WebServer.createURLHandler("/Settings.html.json"); ///< setup handling request from Settings.html
  SettingsHandler->loadCb.attach(&settingsLoadCallback);                           ///< Settings tab - Called then the website loads initially
  SettingsHandler->refreshCb.attach(&settingsRefreshCallback);                     ///< Settings tab - Called periodically to refresh website content
  SettingsHandler->buttonCb.attach(&settingsButtonCallback);                       ///< Settings tab - Called when a button is pressed on the website
  SettingsHandler->setFieldCb.attach(&settingsFieldCallback);                      ///< Settings tab - Called when a field is changed on the website

  URLHandler *HempyHandler = WebServer.createURLHandler("/Hempy.html.json"); ///< setup handling request from Hempy.html (embeds the Stand-alone Hempy module's web interface)
  HempyHandler->loadCb.attach(&ignoreCallback);                              ///< Ignore event, handled by the Stand-alone Hempy module
  HempyHandler->refreshCb.attach(&ignoreCallback);                           ///< Ignore event, handled by the Stand-alone Hempy module

  logToSerials(F("ESP-link ready"), true, 0);
}

/**
  \brief Sets up the MQTT relay
*/
void setupMqtt()
{
  MqttAPI.connectedCb.attach(mqttConnected);
  MqttAPI.disconnectedCb.attach(mqttDisconnected);
  MqttAPI.publishedCb.attach(mqttPublished);
  MqttAPI.dataCb.attach(mqttReceived);

  memset(&ShortMessage[0], 0, MaxShortTextLength); // reset variable to store the Publish to path
  strcat(ShortMessage, MqttLwtTopic);
  MqttAPI.lwt(ShortMessage, MqttLwtMessage, 0, 1); //(topic,message,qos,retain) declares what message should be sent on it's behalf by the broker after Gbox420 has gone offline.
  MqttAPI.setup();
}

void mqttConnected(__attribute__((unused)) void *response)
{
  MqttAPI.subscribe(MqttSubTopic);
  MqttConnected = true;
  // if(Debug) logToSerials(F("MQTT connected"), true);
}

void mqttDisconnected(__attribute__((unused)) void *response)
{
  // if(Debug) logToSerials(F("MQTT disconnected"), true);
  MqttConnected = false;
}

void mqttPublished(__attribute__((unused)) void *response)
{
  // if(Debug) logToSerials(F("MQTT published"), true);
}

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

/**
  \brief Non-blocking NTP time check over ESP-link for TimeLib setSyncProvider()
  \details Guards repeated now() calls during an unsynced outage; uses real NTP time when available and seeds ESP uptime only if unset
*/
time_t getNtpTime()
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
}

/**
  \brief Called when a website is loading on the ESP-link webserver
  \param Url - HTML filename that is getting loaded
*/
void loadCallback(__attribute__((unused)) char *Url)
{
  Main1->websiteLoadEventTrigger(Url); // Runs through all components that are subscribed to this event
}

/**
  \brief Called when a website is refreshing on the ESP-link webserver
  \param Url - HTML filename that is refreshinging
*/
void refreshCallback(__attribute__((unused)) char *Url)
{
  Main1->websiteRefreshEventTrigger(Url);
}

/**
  \brief Called when a button is pressed.
  \param Button - ID of the button HTML element
*/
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

/**
  \brief Called when a field on the website is submitted
  \param Field - Name of the input HTML element
*/
void fieldCallback(char *Field)
{ ///< Called when any field on the website is updated.
  logToSerials(F("ESP field:"), false, 0);
  Main1->commandEventTrigger(Field, WebServer.getArgString());
  saveSettings(ModuleSettings);
}

/**
  \brief Called when the /Settings.html website is loading on the ESP-link webserver
*/
void settingsLoadCallback(__attribute__((unused)) char *Url)
{
  Main1->settingsEvent_Load(Url); // Runs through all components that are subscribed to this event
}

/**
  \brief Called when the /Settings.html website is refreshing on the ESP-link webserver
*/
void settingsRefreshCallback(__attribute__((unused)) char *Url)
{
  Main1->settingsEvent_Refresh(Url);
}

/**
  \brief Called when a button is pressed on the /Settings.html web page.
  \param Button - ID of the button HTML element
*/
void settingsButtonCallback(char *Button)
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
void settingsFieldCallback(char *Field)
{
  if (Debug)
  {
    logToSerials(F("Settings field:"), false, 0);
    logToSerials(&Field, true, 1);
  }
  Main1->settingsEvent_Command(Field, WebServer.getArgString());
  saveSettings(ModuleSettings);
}

/**
  \brief Prints the nRF24L01+ wireless transceiver's status to the Serial log
*/
void getWirelessStatus()
{
  if (Debug)
  {
    logToSerials(F("Wireless report:"), true, 0);
    Wireless.printPrettyDetails();
    logToSerials(F(""), true, 0);
  }
}

/**
  \brief Ignores the incoming load/refresh event. Used when embedding another module's web interface that already handles the event
*/
void ignoreCallback(__attribute__((unused)) char *Url)
{
}