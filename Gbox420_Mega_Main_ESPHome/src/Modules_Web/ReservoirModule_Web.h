#pragma once

/**
 * @file ReservoirModule_Web.h
 * @author GrowBoxGuy (growboxguy@gmail.com)
 * @brief Website component for the Reservoir Module
 * @version 4.20
 *
 * @copyright https://sites.google.com/site/growboxguy
 *
 */

#include "TimeLib.h" // Keeping track of time
#include "../Components_Web/420Common_Web.h"
#include "420Module_Web.h"
#include "../Modules_Web/MainModule_Web.h"
#include "../WirelessCommands_Reservoir.h"

class ReservoirModule_Web : public Common_Web
{
public:
  ReservoirModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::ReservoirModuleSettings *DefaultSettings); ///< constructor
  bool commandEvent(char *Command, char *Data) override;
  void report() override;
  void refresh_Sec() override;
  void refresh_FiveSec() override;
  void updateCommands();
  void sendMessages();
  ReservoirMessages sendCommand(void *CommandToSend, size_t CommandSize);

private:
  bool SyncRequested = true;                     // Trigger a sync with the external Module within 1 second
  bool OnlineStatus = false;                     ///< Start in Offline state, a successful sync will set this to true
  bool LinkUp = false;                           ///< Result of the last wireless write(): false when the module did not acknowledge the message
  uint8_t ReceivedResponse[WirelessPayloadSize]; ///< Data sent back in the acknowledgement.
  unsigned long LastResponseReceived = 0;        // Timestamp of the last response received

protected:
  MainModule *Parent;
  byte WirelessChannel[6];
  Settings::ReservoirModuleSettings *DefaultSettings;
};
