/*! \file
 *  \brief     Aeroponics module with Pressure Tank for Nano
 *  \details   To change the default pin layout / startup settings navigate to: Settings.h
 *  \details   Runs autonomously on an Arduino RF-Nano or Arduino Nano with an nRF24L01+ wireless transceiver.
 *  \details   Supports wireless data exchange with the Main module
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#include "Arduino.h"
#include "avr/wdt.h"  // Watchdog timer for detecting a crash and automatically resetting the board
#include "avr/boot.h" // Watchdog timer related bug fix
#include "printf.h"
#include "Thread.h"                 // Splitting functions to threads for timing
#include "StaticThreadController.h" // Grouping threads
#include "SPI.h"                    // Communication with SPI devices
#include "RF24.h"                   // https://github.com/nRF24/RF24
#include "SerialLog.h"              // Logging messages to Serial
#include "Settings.h"
#include "src/Modules/AeroModule.h"
#include "src/WirelessCommands_Aero.h" // Structs for wireless communication via the nRF24L01 chip, defines the messages exchanged with the main module

/** \name Global variable initialization
 *  \{
 */
char LongMessage[LongMessageLength] = "";     ///< Temp storage for assembling long messages (JSON reports)
char ShortMessage[ShortMessageLength] = "";   ///< Temp storage for assembling short messages (Log entries, Error messages)
uint8_t ReceivedMessage[WirelessPayloadSize]; ///< Stores the latest received wireless package. A fixed array instead of malloc(): no heap allocation (and no unchecked NULL pointer) on the small Nano memory
uint32_t ReceivedMessageTimestamp = millis(); ///< Stores the timestamp when the last wireless exchange was completed
static const time_t MinValidTime = 1776702000UL; ///< 2026-04-20: a received time before this means the Main module's clock is not set yet
/** \} */

/** \name Component initialization
 *  \{
 */
HardwareSerial &ArduinoSerial = Serial;       ///< Reference to the Arduino Serial
Settings *ModuleSettings = loadSettings();    ///< Settings loaded from the EEPROM. Persistent between reboots, defaults are in Settings.h
bool &Debug = ModuleSettings->Debug;          ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
bool &Metric = ModuleSettings->Metric;        ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch
AeroModule *AeroMod1;                         ///< Represents an Aeroponics tote with solenoid, pressure pump..etc
RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< The NRF24L01 wireless chip (CE, CSN pins are hard wired on the Arduino Nano RF)
/** \} */

/** \name Thread initialization
 *  \{
 */
Thread TimeCriticalThread = Thread(); ///< Triggers processTimeCriticalStuff()
Thread OneSecThread = Thread();       ///< Triggers run1sec()
Thread FiveSecThread = Thread();      ///< Triggers run5sec()
Thread MinuteThread = Thread();       ///< Triggers run1min()
StaticThreadController<4> ThreadControl(&TimeCriticalThread, &OneSecThread, &FiveSecThread, &MinuteThread); ///< Checks every thread in loop()
/** \} */

/** \brief Runs once at startup: sets up serial output, the wireless link, threads and the Aeroponics module */
void setup()
{
  ArduinoSerial.begin(115200); // Nano console output
  pinMode(LED_BUILTIN, OUTPUT); // Onboard LED - Heartbeat every second to confirm code is running
  printf_begin();
  logToSerials(F(""), true, 0);                               // New line
  logToSerials(F("Aeroponics module initializing"), true, 0); // logs to the Arduino serial, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3
  wdt_enable(WDTO_8S);                                        // Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();                                          // fix watchdog not loading sketch after a reset error on Mega2560
  struct AeroModuleCommand BlankCommand = {AeroMessages::AeroModuleCommand1};
  memcpy(ReceivedMessage, &BlankCommand, sizeof(struct AeroModuleCommand)); // Copy a blank command to the ReceivedMessage buffer. Without this ReceivedMessage would contain random data
  setSyncProvider(updateTime);
  setSyncInterval(3600); // Sync time every hour with the main module

  // Setting up wireless module
  InitializeWireless();

  // Threads - Setting up how often threads should be triggered and what functions to call when the trigger fires
  TimeCriticalThread.setInterval(100); // 100ms, 0.1sec
  TimeCriticalThread.onRun(processTimeCriticalStuff);
  OneSecThread.setInterval(1000); // 1000ms, 1sec
  OneSecThread.onRun(run1sec);
  FiveSecThread.setInterval(5000);
  FiveSecThread.onRun(run5sec);
  MinuteThread.setInterval(60000);
  MinuteThread.onRun(run1min);

  // Create the Aeroponics Module object
  AeroMod1 = new AeroModule(F("Aero1"), &ModuleSettings->AeroModule1); // This object represents the entire Aeroponics module with all components in it. Receives its name and the settings loaded from the EEPROM as parameters

  logToSerials(F("Aero module running"), true, 0);
}

/** \brief (Re)initializes the nRF24L01+ wireless transceiver and starts listening for the Main module */
void InitializeWireless()
{
  logToSerials(F("(re)Initializing wireless transceiver"), false, 0);
  pinMode(WirelessCSNPin, OUTPUT);
  digitalWrite(WirelessCSNPin, HIGH);
  pinMode(WirelessCEPin, OUTPUT);
  digitalWrite(WirelessCEPin, HIGH);
  if (!Wireless.begin())
  {
    logToSerials(F("nRF24L01+ not responding"), true, 0);
  }
  Wireless.powerDown();
  Wireless.setDataRate(RF24_250KBPS);           // Set the speed to slow - has longer range + No need for faster transmission, Other options: RF24_2MBPS, RF24_1MBPS
  Wireless.setCRCLength(RF24_CRC_16);           // RF24_CRC_8 for 8-bit or RF24_CRC_16 for 16-bit
  Wireless.setPALevel(RF24_PA_MAX);             // RF24_PA_MIN=-18dBm, RF24_PA_LOW=-12dBm, RF24_PA_HIGH=-6dBm, and RF24_PA_MAX=0dBm.
  Wireless.setPayloadSize(WirelessPayloadSize); // The number of bytes in the payload. This implementation uses a fixed payload size for all transmissions
  Wireless.enableDynamicPayloads();
  Wireless.enableAckPayload();
  Wireless.openReadingPipe(1, WirelessChannel);
  Wireless.startListening();
  Wireless.powerUp();  // Not necessary, startListening should switch back to normal power mode
  Wireless.flush_tx(); // Dump all previously cached but unsent ACK messages from the TX FIFO buffer (Max 3 are saved)
  Wireless.flush_rx(); // Dump all previously received messages from the RX FIFO buffer (Max 3 are saved)
  logToSerials(F("done"), true, 3);
  ReceivedMessageTimestamp = millis(); // Reset timeout counter
}

/** \brief Runs repeatedly: triggers the timed threads and checks for wireless messages */
void loop()
{
  ThreadControl.run(); // loop only checks if it's time to trigger one of the threads (run1sec(), run5sec(),run1min()..etc)
  getWirelessData();   // Checks for a control package from the main module
}

/** \name Threads
 *  \{
 */

/** \brief Runs every 100ms: handles the parts of the module that need precise timing (pressure monitoring, pump and solenoid control) */
void processTimeCriticalStuff()
{
  AeroMod1->processTimeCriticalStuff();
}

/** \brief Runs every second: resets the watchdog, blinks the built-in LED and refreshes the module */
void run1sec()
{
  wdt_reset(); // reset watchdog timeout
  heartBeat(); // Blinks built-in led
  AeroMod1->run1sec();
}

/** \brief Runs every 5 seconds: refreshes the module (reads the sensors, reports, updates the response for the Main module) */
void run5sec()
{
  wdt_reset();
  AeroMod1->run5sec();
}

/** \brief Runs every minute: refreshes the module and saves changed settings to the EEPROM */
void run1min()
{
  wdt_reset();
  AeroMod1->run1min();
  saveSettings(ModuleSettings); // Only writes the bytes that changed, so an unchanged setting is never written
  // getWirelessStatus();   // USES TOO MUCH MEMORY, causes crash
}

/** \brief Toggles the built-in LED, shows that the sketch is running */
void heartBeat()
{
  static bool ledStatus;
  ledStatus = !ledStatus;
  digitalWrite(LED_BUILTIN, ledStatus);
}

/** \} */

/** \name Wireless communication
 *  \{
 */

/** \brief Checks for a message from the Main module and processes it
 *  \details Resets the nRF24L01+ when no complete message exchange was finished within WirelessReceiveTimeout */
void getWirelessData()
{
  if (Wireless.available())
  {
    Wireless.read(ReceivedMessage, WirelessPayloadSize);
    if (timeStatus() != timeSet)
    {
      updateTime(); // Updating internal timer. Only syncs when the received message is a module command (it carries the time)
    }
    if (AeroMod1->processCommand(ReceivedMessage))
    {
      ReceivedMessageTimestamp = millis(); // Reset the timer after the last message was exchanged
    }
  }
  if (millis() - ReceivedMessageTimestamp > WirelessReceiveTimeout)
  {
    InitializeWireless();
  }
}

/** \brief Prints the state of the nRF24L01+ to the serial output (debug only, uses a lot of memory) */
void getWirelessStatus()
{
  if (Debug)
  {
    logToSerials(F("Wireless report:"), true, 0);
    wdt_reset();
    Wireless.printPrettyDetails();
    logToSerials(F(""), true, 0); // Just a line break after the report
  }
}

/** \brief Syncs the clock with the time sent by the Main module
 *  \details Also the time sync provider of the Time library, called when a new sync is due.
 *  \return The received time, or 0 when the latest message is not a module command or its time is invalid */
time_t updateTime()
{
  if (((AeroCommonTemplate *)ReceivedMessage)->SequenceID != AeroMessages::AeroModuleCommand1)
    return 0; // The buffer holds a different message: reading its bytes as a time would set a random date
  time_t ReceivedTime = ((AeroModuleCommand *)ReceivedMessage)->Time;
  if (ReceivedTime >= MinValidTime)
  {
    setTime(ReceivedTime);
    logToSerials(F("Clock synced"), true, 0);
    return ReceivedTime;
  }
  logToSerials(F("Clock out of sync"), true, 0);
  return 0;
}

/** \} */