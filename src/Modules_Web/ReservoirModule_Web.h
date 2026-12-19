/**
 * @file ReservoirModule_Web.h
 * @author GrowBoxGuy (growboxguy@gmail.com)
 * @brief Website component for the Reservoir Module
 * @details Allows controlling the Reservoir module wirelessly and receiving a status report from it
 * @version 4.20
 *
 * @copyright https://sites.google.com/site/growboxguy
 *
 */

#pragma once

#include "TimeLib.h" // Keeping track of time
#include "../Components_Web/420Common_Web.h"
#include "420Module_Web.h"
#include "../Modules_Web/MainModule_Web.h"
#include "../WirelessCommands_Reservoir.h"

/**
  \brief This class represents the website component of a ReservoirModule
  \details Relays Website/MQTT commands to the Reservoir module over the nRF24L01+ wireless link and receives its sensor readings.
  The commands are described in WirelessCommands_Reservoir.h. A request flag stays set until the module confirms it in its response.
  Website commands: T (tare the reservoir scale), TW (tare the waste reservoir scale)
*/
class ReservoirModule_Web : public Common_Web
{
public:
  /** \brief Constructor: loads the stored settings, sets the wireless address and subscribes to the report, refresh and command queues
   *  \param Name            Name of the instance, stored in flash: F("..") The name is also used as the wireless pipe address
   *  \param Parent          The Main module that owns the wireless transmitter
   *  \param DefaultSettings Stored settings of the Reservoir module */
  ReservoirModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::ReservoirModuleSettings *DefaultSettings);

  /** \brief Processes the commands received from the MQTT subscription or from the ESP-link website
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command, not used
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  void report() override;          ///< Reports the current state in JSON format to the serial output
  void refresh_Sec() override;     ///< Starts a message exchange if one was requested
  void refresh_FiveSec() override; ///< Starts a message exchange with the module
  void updateCommands();           ///< Updates the content of the module command sent to the module: time and logging settings
  void sendMessages();             ///< Exchanges all messages with the Reservoir module. Stops early when the module does not acknowledge a message

  /** \brief Sends a single command and processes the response received in the Acknowledgement package
   *  \param CommandToSend Pointer to the command struct, the first byte is its SequenceID
   *  \param CommandSize   Size of the command struct in bytes, limited to WirelessPayloadSize
   *  \return SequenceID of the received response, ReservoirMessages::ReservoirReset if there was no response */
  ReservoirMessages sendCommand(void *CommandToSend, size_t CommandSize);

private:
  bool SyncRequested = true;                     ///< Trigger a sync with the external Module within 1 second
  bool OnlineStatus = false;                     ///< Start in Offline state, a successful sync will set this to true
  bool LinkUp = false;                           ///< Result of the last wireless write(): false when the module did not acknowledge the message
  uint8_t ReceivedResponse[WirelessPayloadSize]; ///< Data sent back in the acknowledgement.
  unsigned long LastResponseReceived = 0;        ///< Timestamp of the last response received

protected:
  MainModule *Parent;                                  ///< The Main module that owns the wireless transmitter
  byte WirelessChannel[6];                             ///< Wireless pipe address of the module (5 bytes + null terminator), copied from the Name
  Settings::ReservoirModuleSettings *DefaultSettings;  ///< Stored settings of the Reservoir module
};