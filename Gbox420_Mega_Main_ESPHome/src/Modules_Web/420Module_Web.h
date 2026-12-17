#pragma once

#include <Arduino.h>
#include <TimeLib.h> // Keeping track of time
#include <SPI.h>
#include "../../Settings.h"
#include "../Helpers.h"
#include "../Components_Web/420Common_Web.h"
#include "../Components/420Module.h"

///< Extends the Module class with functions to interact with an HTTP / HTML based user interface hosted by the Main module

class Module_Web : virtual public Common_Web, virtual public Module
{
public:
  Module_Web(const __FlashStringHelper *Name);         ///< constructor
  void addToCommandQueue(Common_Web *Subscriber);      ///< Subscribing to commands from external systems (MQTT, HTTP): Calls the commandEvent() method
  void commandEventTrigger(char *Command, char *Data); ///< Notifies the subscribed components of an incoming command. Command: combination of the Name of the component and a command (like Pump1_On, Light1_Brightness). Data: Optional value, passed as a character array (can be parsed to int/float/boolean)
  void refresh_FiveSec() override;                     ///< Reports every subscribed component
  // char *settingsToJSON();

protected:
  void setDebug(bool DebugEnabled);
  char *getDebugText();
  void setMetric(bool MetricEnabled);
  char *getMetricText();
  Common_Web *CommandQueue[QueueDepth] = {};
  uint8_t CommandQueue_Count = 0;
  bool RefreshAllRequested = false; ///< Set when the Metric setting changes. Nothing in this module reads it
};
