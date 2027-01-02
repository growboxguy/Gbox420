/*! \file
 *  \brief     Reservoir module for Nano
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
#include "SPI.h"                    // allows you to communicate with SPI devices, with the Arduino as the master device
#include "RF24.h"                   // https://github.com/nRF24/RF24
#include "SerialLog.h"              // Logging debug messages to Serial
#include "Settings.h"
#include "src/Modules/ReservoirModule.h"
#include "src/WirelessCommands_Reservoir.h" // Structs for wireless communication via the nRF24L01 chip, defines the messages exchanged with the main module

/** \name Global variable initialization
 *  \{
 */
char LongMessage[LongMessageLength] = "";     ///< Temp storage for assembling long messages (JSON reports)
char ShortMessage[ShortMessageLength] = "";   ///< Temp storage for assembling short messages (Log entries, Error messages)
uint8_t ReceivedMessage[WirelessPayloadSize]; ///< Stores the latest received wireless package. A fixed array instead of malloc(): no heap allocation on the small Nano memory
uint32_t ReceivedMessageTimestamp = millis(); ///< Stores the timestamp when the last wireless exchange was completed
static const time_t MinValidTime = 1776702000UL; ///< 2026-04-20: a received time before this means the Main module's clock is not set yet
/** \} */

/** \name Component initialization
 *  \{
 */
HardwareSerial &ArduinoSerial = Serial;       ///< Reference to the Arduino Serial
Settings *ModuleSettings = loadSettings();                     ///< Settings loaded from the EEPROM. Persistent between reboots, defaults are in Settings.h
bool &Debug = ModuleSettings->Debug;       ///< Set the global Debug variable to the value loaded from the EEPROM, turns on/off debug messages on the Serial output
bool &Metric = ModuleSettings->Metric;     ///< Set the global Metric variable to the value loaded from the EEPROM, switches between Metric/Imperial units across the sketch
ReservoirModule *ReservoirMod1;               ///< Represents a Reservoir tote with water temperature, pH, TDS and weight sensors
RF24 Wireless(WirelessCEPin, WirelessCSNPin); ///< The NRF24L01 wireless chip (CE, CSN pins are hard wired on the Arduino Nano RF)
/** \} */

/** \name Thread initialization
 *  \{
 */
Thread OneSecThread = Thread();  ///< Triggers run1sec()
Thread FiveSecThread = Thread(); ///< Triggers run5sec()
Thread MinuteThread = Thread();  ///< Triggers run1min()
StaticThreadController<3> ThreadControl(&OneSecThread, &FiveSecThread, &MinuteThread); ///< Checks every thread in loop()
/** \} */

/** \brief Runs once at startup: sets up the wireless link and creates the Reservoir module.
 *         Settings are loaded by the global ModuleSettings initialization before setup() runs. */
void setup()
{
  ArduinoSerial.begin(115200); // Nano console output
  printf_begin();
  logToSerials(F(""), true, 0);                              // New line
  logToSerials(F("Reservoir module initializing"), true, 0); // logs to the Arduino serial, adds new line after the text (true), and uses no indentation (0). More on why texts are in F(""):  https://gist.github.com/sticilface/e54016485fcccd10950e93ddcd4461a3
  wdt_enable(WDTO_8S);                                       // Watchdog timeout set to 8 seconds, if watchdog is not reset every 8 seconds it assumes a lockup and resets the sketch
  boot_rww_enable();                                         // fix watchdog not loading sketch after a reset error on Mega2560
  struct ReservoirModuleCommand BlankCommand = {ReservoirMessages::ReservoirModuleCommand1};
  memcpy(ReceivedMessage, &BlankCommand, sizeof(struct ReservoirModuleCommand)); // Copy a blank command to the ReceivedMessage buffer. Without this ReceivedMessage would contain random data
  setSyncProvider(updateTime);
  setSyncInterval(3600); // Sync time every hour with the main module

  // Setting up wireless module
  InitializeWireless();

  // Threads - Setting up how often threads should be triggered and what functions to call when the trigger fires
  OneSecThread.setInterval(1000); // 1000ms
  OneSecThread.onRun(run1sec);
  FiveSecThread.setInterval(5000);
  FiveSecThread.onRun(run5sec);
  MinuteThread.setInterval(60000);
  MinuteThread.onRun(run1min);

  // Create the Reservoir Module object
  ReservoirMod1 = new ReservoirModule(F("Res1"), &ModuleSettings->Res1); // This object represents the entire Reservoir module with all components in it. Receives its name and the settings loaded from the EEPROM as parameters

  logToSerials(F("Setup ready, starting loops:"), true, 0);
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

/** \brief Runs every second: resets the watchdog and refreshes the module */
void run1sec()
{
  wdt_reset();
  ReservoirMod1->run1sec(); // Calls refresh_Sec() on every component subscribed to the one second queue
}

/** \brief Runs every 5 seconds: refreshes the module (reads the sensors, reports, updates the response for the Main module) */
void run5sec()
{
  wdt_reset();
  ReservoirMod1->run5sec();
}

/** \brief Runs every minute: refreshes the module (TDS reading) and saves changed settings to the EEPROM */
void run1min()
{
  wdt_reset();
  ReservoirMod1->run1min();
  saveSettings(ModuleSettings); // Only writes the bytes that changed, so an unchanged setting is never written
  // getWirelessStatus();   // USES TOO MUCH MEMORY!
}

/** \} */

/** \name Wireless communication
 *  \{
 */

/** \brief Checks for a message from the Main module and processes it
 *  \details Resets the nRF24L01+ when no complete message exchange was finished within WirelessReceiveTimeout.
 *           A stalled exchange is also dropped by ReservoirModule::refresh_Sec() after WirelessMessageTimeout. */
void getWirelessData()
{
  if (Wireless.available())
  {
    Wireless.read(ReceivedMessage, WirelessPayloadSize);
    if (timeStatus() != timeSet)
    {
      updateTime(); // Updating internal timer. Only syncs when the received message is a module command (it carries the time)
    }
    if (ReservoirMod1->processCommand(ReceivedMessage))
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
    Wireless.printPrettyDetails();
    logToSerials(F(""), true, 0); // Just a line break after the report
  }
}

/** \brief Syncs the clock with the time sent by the Main module
 *  \details Also the time sync provider of the Time library, called when a new sync is due.
 *  \return The received time, or 0 when the latest message is not a module command or its time is invalid */
time_t updateTime()
{
  if (((ReservoirCommonTemplate *)ReceivedMessage)->SequenceID != ReservoirMessages::ReservoirModuleCommand1)
    return 0; // The buffer holds a different message: reading its bytes as a time would set a random date
  time_t ReceivedTime = ((ReservoirModuleCommand *)ReceivedMessage)->Time;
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
