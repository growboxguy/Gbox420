/*! \file
 *  \brief     Website component of a Hempy module
 *  \details   Allows controlling the HempyModule wirelessly and receiving a status report from it
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "TimeLib.h" // Keeping track of time
#include "../Components_Web/420Common_Web.h"
#include "420Module_Web.h"
#include "../Modules_Web/MainModule_Web.h"
#include "../WirelessCommands_Hempy.h"

/**
  \brief This class represents the website component of a HempyModule
  \details Relays Settings/MQTT/Website commands to the Hempy module over the nRF24L01+ wireless link and receives its sensor readings.
  The module controls two buckets. The commands are described in WirelessCommands_Hempy.h.
  A request flag stays set until the module confirms it in its response.
  Website commands (B1.. for Bucket 1, B2.. for Bucket 2): On, Off, Dis, TareB, TareDW,
  WI, SW, MW, DT, ET, PS, T, D (settings, value sent as data). Example: B1On, B2TareB, B1WI
*/
class HempyModule_Web : public Common_Web
{
public:
  /** \brief Constructor: loads the stored settings, sets the wireless address and subscribes to the report, refresh and command queues
   *  \param Name            Name of the instance, stored in flash: F("..") The name is also used as the wireless pipe address
   *  \param Parent          The Main module that owns the wireless transmitter
   *  \param DefaultSettings Stored settings of the Hempy module */
  HempyModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::HempyModuleSettings *DefaultSettings);

  /** \brief Processes the commands received from the MQTT subscription or from the ESP-link website
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command (used by the settings commands)
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  void report() override;          ///< Reports the current state of both buckets in JSON format to the serial output
  void refresh_Sec() override;     ///< Starts a message exchange if one was requested
  void refresh_FiveSec() override; ///< Starts a message exchange with the module
  void updateCommands();           ///< Updates the content of the commands sent to the module: time, logging settings, stored settings of both buckets
  void sendMessages();             ///< Exchanges all messages with the Hempy module. Stops early when the module does not acknowledge a message

  /** \brief Clears the pending request flags of a bucket command
   *  \details Commands are not queued for an offline module, they must not fire hours later when it comes back
   *  \param C The bucket command to clear */
  static void dropPendingCommands(HempyBucketCommand1 &C);

  /** \brief Sends a single command and processes the response received in the Acknowledgement package
   *  \param CommandToSend Pointer to the command struct, the first byte is its SequenceID
   *  \param CommandSize   Size of the command struct in bytes, limited to WirelessPayloadSize
   *  \return SequenceID of the received response, HempyMessages::HempyReset if there was no response */
  HempyMessages sendCommand(void *CommandToSend, size_t CommandSize);

private:
  bool SyncRequested = true;                     ///< Trigger a sync with the external Module within 1 second
  bool OnlineStatus = false;                     ///< Start in Offline state, a successful sync will set this to true
  bool LinkUp = false;                           ///< Result of the last wireless write(): false when the module did not acknowledge the message
  uint8_t ReceivedResponse[WirelessPayloadSize]; ///< Data sent back in the acknowledgement.
  unsigned long LastResponseReceived = 0;        ///< Timestamp of the last response received

protected:
  MainModule *Parent;                              ///< The Main module that owns the wireless transmitter
  byte WirelessChannel[6];                         ///< Wireless pipe address of the module (5 bytes + null terminator), copied from the Name
  Settings::HempyModuleSettings *DefaultSettings;  ///< Stored settings of the Hempy module
};