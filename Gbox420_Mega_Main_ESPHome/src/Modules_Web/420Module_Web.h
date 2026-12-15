#pragma once

#include "Arduino.h"
#include "../../libraries/ELClient/ELClient.h"          ///< ESP-link
#include "../../libraries/ELClient/ELClientWebServer.h" ///< ESP-link - WebServer API
#include "../../libraries/ELClient/ELClientRest.h"      ///< ESP-link - REST API
#include "../../libraries/ELClient/ELClientMqtt.h"      // ESP-link - MQTT protocol for sending and receiving IoT messages
#include "../../libraries/ELClient/ELClientCmd.h"       ///< ESP-link - Get current time from the internet using NTP
#include <TimeLib.h>                              // Keeping track of time
#include "SPI.h"
#include "../../Settings.h"
#include "../Helpers.h"
#include "../Components_Web/420Common_Web.h"
#include "../Components/420Module.h"

///< Extends the Module class with functions to interact with an HTTP / HTML based user interface hosted by the Main module

//extern ELClientWebServer WebServer;
//extern ELClientRest PushingBoxRestAPI; //, HomeAssistantRestAPI;
//extern ELClientMqtt MqttAPI;
//extern bool MqttConnected;
class Sound_Web;

class Module_Web : virtual public Common_Web, virtual public Module
{
public:
  Module_Web(const __FlashStringHelper *Name);                        ///< constructor
  void addToCommandQueue(Common_Web *Subscriber);                     ///< Subscribing to commands from external systems (MQTT, HTTP): Calls the commandEvent() method
  void commandEventTrigger(char *Command, char *Data);                ///< Notifies the subscribed components of an incoming command. Command: combination of the Name of the component and a command (like Pump1_On, Light1_Brightness). Data: Optional value, passed as a character array (can be parsed to int/float/boolean)
  void refresh_FiveSec();
  void refresh_Minute();
  char *settingsToJSON();
  void settingsEvent_Command(__attribute__((unused)) char *Command, __attribute__((unused)) char *Data); ///< Gets called a button is clicked or a field is submitted on the /Settings.html page
  void addToLog(const __FlashStringHelper *Text, uint8_t Indent = 3);                                    ///< Add a Log entry that is displayed on the web interface
  void addToLog(const char *Text, uint8_t Indent = 3);                                                   ///< Add a Log entry that is displayed on the web interface
  char *eventLogToJSON(bool IncludeKey = false, bool ClearBuffer = true);                                ///< Creates a JSON array: ["Log1","Log2","Log3",...,"LogN"] and loads it to LongMessage buffer
  Sound_Web *SoundFeedback = NULL;
  Sound_Web *getSoundObject();

private:
protected:
  void setDebug(bool DebugEnabled);
  char *getDebugText();
  void setMetric(bool MetricEnabled);
  char *getMetricText();
  Common_Web *CommandQueue[QueueDepth] = {};
  uint8_t CommandQueue_Count = 0;
  bool RefreshAllRequested = false;  
};