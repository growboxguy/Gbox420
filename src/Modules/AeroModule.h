/*! \file
 *  \brief     Aeroponics module: an autonomous module with an Arduino Nano that controls an Aeroponics tote with a pressure tank
 *  \details   Responsible for setting up the components attached to the module (pressure sensor, pump, weight sensor, spray logic),
 *             updating their statuses and reporting it to the Main module wirelessly.
 *             Listens and reacts to wireless commands from the Main module.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <RF24.h> // https://github.com/nRF24/RF24
#include "../Components/420Common.h"
#include "../Components/420Module.h"
#include "../WirelessCommands_Aero.h"

// forward declaration
class Sound;
class Aeroponics;
class PressureSensor;
class PressurePump;
class WeightSensor;
extern RF24 Wireless; ///< The nRF24L01+ wireless transceiver, defined in the sketch

/**
  \brief Autonomous module controlling an Aeroponics tote with a pressure tank, controlled wirelessly by the Main module
  \details The Main module is always the Transmitter. Every command is answered with a response that was pre-loaded
  into the Acknowledgement (ACK) payload before the command arrived, so the response to a command is always the one
  prepared after the previous command. The exchange starts with an AeroReset message.
*/
class AeroModule : public Module
{
public:
  /** \brief Constructor: creates the components and subscribes to the one and five second refresh queues
   *  \param Name            Name of the object, stored in flash: F("..")
   *  \param DefaultSettings Pointer to the stored serial-reporting settings of the module, loaded from the EEPROM. Defined in Settings.h */
  AeroModule(const __FlashStringHelper *Name, Settings::AeroponicsModuleSettings *DefaultSettings);

  Sound *Sound1 = nullptr;          ///< Piezo speaker - sound feedback
  PressureSensor *Pres1 = nullptr;  ///< Pressure sensor
  PressurePump *Pump1 = nullptr;    ///< High pressure pump
  Aeroponics *Aero1 = nullptr;      ///< Logic to control the Aeroponics system with a pressure tank
  WeightSensor *Weight1 = nullptr;  ///< Tote weight sensor

  void report() override {}        ///< Nothing to report: the components report themselves
  void refresh_Sec() override;     ///< Drops a message exchange that stalled and reloads the first response
  void refresh_FiveSec() override; ///< Reports every component and updates the response sent to the Main module

  /** \brief Processes time-critical module work
   *  \details Called every 0.1 seconds. */
  void processTimeCriticalStuff();

  /** \brief Processes a command received from the Main module
   *  \param ReceivedCommand Pointer to the received message, the first byte is its SequenceID
   *  \return true when the last command of the exchange was received, false otherwise */
  bool processCommand(void *ReceivedCommand);

  /** \brief Updates the state and sensor values in the first Aeroponics response sent to the Main module */
  void updateResponse();

  /** \brief Loads the response that is sent back to the next command into the ACK buffer of the radio
   *  \param NewSequenceID SequenceID of the response to load */
  void updateAckData(AeroMessages NewSequenceID);

private:
  unsigned long LastMessageReceived = 0; ///< Timestamp of the last received wireless message

  /** \brief Logs a module command to the serial output
   *  \param Command Command to log */
  void logModuleCommand(const AeroModuleCommand *Command);

  /** \brief Logs the first Aeroponics command to the serial output
   *  \param Command Command to log */
  void logCommand1(const AeroCommand_P1 *Command);

  /** \brief Logs the second Aeroponics command to the serial output
   *  \param Command Command to log */
  void logCommand2(const AeroCommand_P2 *Command);
};
