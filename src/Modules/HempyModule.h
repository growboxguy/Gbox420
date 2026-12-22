/*! \file
 *  \brief     Hempy module: an autonomous module with an Arduino Nano that supports two Hempy buckets
 *  \details   Responsible for setting up the components attached to the module (weight sensors, pumps),
 *             updating their statuses and reporting it to the Main module wirelessly.
 *             Listens and reacts to wireless commands from the Main module.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <RF24.h> // https://github.com/nRF24/RF24
#include "../Components/420Common.h"
#include "../Components/420Module.h"
#include "../WirelessCommands_Hempy.h"

// forward declaration
class Sound;
class WeightSensor;
class WaterPump;
class HempyBucket;
extern RF24 Wireless; ///< The nRF24L01+ wireless transceiver, defined in the sketch

/**
  \brief Autonomous module supporting two Hempy buckets, controlled wirelessly by the Main module
  \details The Main module is always the Transmitter. Every command is answered with a response that was pre-loaded
  into the Acknowledgement (ACK) payload before the command arrived, so the response to a command is always the one
  prepared after the previous command. The exchange starts and ends with a HempyReset message.
*/
class HempyModule : public Module
{
public:
  /** \brief Constructor: creates the components, loads the stored settings and subscribes to the one and five second refresh queues
   *  \param Name            Name of the object, stored in flash: F("..")
   *  \param DefaultSettings Stored settings of the module, loaded from the EEPROM. Defined in Settings.h */
  HempyModule(const __FlashStringHelper *Name, Settings::HempyModuleSettings &DefaultSettings);

  Sound *Sound1 = nullptr;           ///< Pointer to a Piezo speaker - sound feedback
  WeightSensor *WeightB1 = nullptr;  ///< Weight sensor under Bucket 1
  WeightSensor *WeightB2 = nullptr;  ///< Weight sensor under Bucket 2
  HempyBucket *Bucket1 = nullptr;    ///< Watering logic of Bucket 1
  HempyBucket *Bucket2 = nullptr;    ///< Watering logic of Bucket 2
  WaterPump *Pump1 = nullptr;        ///< Pump watering Bucket 1
  WaterPump *Pump2 = nullptr;        ///< Pump watering Bucket 2

  /** \brief Does nothing: the components report themselves */
  void report() override {}

  /** \brief Drops a message exchange that stalled and reloads the first response */
  void refresh_Sec() override;

  /** \brief Reports every component and updates the response sent to the Main module */
  void refresh_FiveSec() override;

  /** \brief Processes a command received from the Main module
   *  \param Command Pointer to the received message, the first byte is its SequenceID
   *  \return true when the last command of the exchange was received, false otherwise */
  bool processCommand(void *Command);

  /** \brief Updates the status values in the responses sent to the Main module */
  void updateResponse();

  /** \brief Loads the response that is sent back to the next command into the ACK buffer of the radio
   *  \param NewSequenceID SequenceID of the response to load */
  void updateAckData(HempyMessages NewSequenceID);

private:
  uint32_t LastMessageReceived = 0; ///< Timestamp of the last received wireless message

  /** \brief Processes the first command package of a bucket: requests, pump settings
   *  \param Command  The received command
   *  \param Bucket   The bucket the command is for
   *  \param Weight   The weight sensor of the bucket
   *  \param Pump     The pump of the bucket
   *  \param Response The response with the confirmation flags, sent to the Main module */
  void processBucketCommand1(const HempyBucketCommand1 *Command, HempyBucket *Bucket, WeightSensor *Weight, WaterPump *Pump, HempyBucketResponse1 &Response);

  /** \brief Processes the second command package of a bucket: watering targets
   *  \param Command The received command
   *  \param Bucket  The bucket the command is for */
  void processBucketCommand2(const HempyBucketCommand2 *Command, HempyBucket *Bucket);

  /** \brief Logs the content of a module command to the serial output
   *  \param Command The received module command */
  void logModuleCommand(const HempyModuleCommand *Command);

  /** \brief Logs the content of the first bucket command to the serial output
   *  \param Command The received bucket command */
  void logBucketCommand1(const HempyBucketCommand1 *Command);

  /** \brief Logs the content of the second bucket command to the serial output
   *  \param Command The received bucket command */
  void logBucketCommand2(const HempyBucketCommand2 *Command);
};
