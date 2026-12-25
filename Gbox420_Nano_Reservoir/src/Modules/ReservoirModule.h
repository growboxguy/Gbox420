/*! \file
 *  \brief     Module for monitoring a nutrient reservoir
 *  \details   Measures pH, TDS, water/air temperature, humidity and the weight of the reservoir and the waste reservoir.
 *             Responsible for setting up the components attached to the Reservoir module (Temperature/Weight/pH sensors..),
 *             and reporting the sensor readings to the Main module wirelessly.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include <RF24.h> // https://github.com/nRF24/RF24
#include "../Components/420Common.h"
#include "../Components/420Module.h"
#include "../WirelessCommands_Reservoir.h"

// forward declaration
class Sound;
class DHTSensor;
class PHSensor;
class TDSSensor;
class WaterTempSensor;
class WeightSensor;
extern RF24 Wireless; ///< The nRF24L01+ wireless transceiver, defined in the sketch

/**
  \brief Autonomous module monitoring a nutrient reservoir, controlled wirelessly by the Main module
  \details The Main module is always the Transmitter. Every command is answered with a response that was pre-loaded
  into the Acknowledgement (ACK) payload before the command arrived, so the response to a command is always the one
  prepared after the previous command. The exchange starts with a ReservoirReset message.
*/
class ReservoirModule : public Module
{
public:
  /** \brief Constructor: creates the components and subscribes this module to the one and five second refresh queues
   *  \param Name            Name of the object, stored in flash: F("..")
   *  \param DefaultSettings Pointer to the stored settings of the module, loaded from the EEPROM. Defined in Settings.h */
  ReservoirModule(const __FlashStringHelper *Name, Settings::ReservoirModuleSettings *DefaultSettings);

  Sound *Sound1 = nullptr;           ///< Pointer to a Piezo speaker - sound feedback
  DHTSensor *DHT1 = nullptr;         ///< Pointer to a Digital Humidity Sensor object measuring the air temperature and humidity around the reservoir
  PHSensor *PHSen1 = nullptr;        ///< pH sensor
  TDSSensor *TDS1 = nullptr;         ///< TDS sensor
  WaterTempSensor *WTemp1 = nullptr; ///< Water temperature sensor
  WeightSensor *Weight1 = nullptr;   ///< Reservoir weight sensor
  WeightSensor *WeightWR = nullptr;  ///< Waste reservoir weight sensor

  void report() override {}        ///< Nothing to report: the components report themselves
  void refresh_Sec() override;     ///< Drops a message exchange that stalled and reloads the first response
  void refresh_FiveSec() override; ///< Reports every component and updates the response sent to the Main module

  /** \brief Processes a command received from the Main module
   *  \param Command Pointer to the received message, the first byte is its SequenceID
   *  \return true only for a ReservoirCommand1 received when the sensor response is the next ACK payload,
   *          false for other commands and unknown sequence IDs */
  bool processCommand(void *Command);

  void updateResponse(); ///< Updates the sensor readings in the response sent to the Main module

  /** \brief Loads the response that is sent back to the next command into the ACK buffer of the radio
   *  \param NewSequenceID SequenceID of the response to load */
  void updateAckData(ReservoirMessages NewSequenceID);

private:
  unsigned long LastMessageReceived = 0; ///< Timestamp of the last wireless message received

  void logModuleCommand(const ReservoirModuleCommand *Command); ///< Logs the content of a module command to the serial output
  void logCommand(const ReservoirCommand *Command);             ///< Logs the content of a reservoir command to the serial output
};
