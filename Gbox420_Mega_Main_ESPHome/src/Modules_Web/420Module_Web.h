/*! \file
 *  \brief     Extends the Module class with functions to interact with an HTTP / HTML based user interface hosted by the Main module
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include <Arduino.h>
#include <TimeLib.h> // Keeping track of time
#include <SPI.h>
#include "../../Settings.h"
#include "../Helpers.h"
#include "../Components_Web/420Common_Web.h"
#include "../Components/420Module.h"

/**
  \brief Extends the Module class with functions to interact with an HTTP / HTML based user interface hosted by the Main module
  \details Components subscribe to external commands (MQTT, HTTP) with addToCommandQueue(), commandEventTrigger() forwards incoming commands to them.
*/
class Module_Web : virtual public Common_Web, virtual public Module
{
public:
  /** \brief Constructor
   *  \param Name Name of the module, stored in flash: F("..") */
  Module_Web(const __FlashStringHelper *Name);

  /** \brief Subscribing to commands from external systems (MQTT, HTTP): Calls the commandEvent() method
   *  \details When the queue is full an error is logged and the subscriber is not added
   *  \param Subscriber The component to notify of incoming commands */
  void addToCommandQueue(Common_Web *Subscriber);

  /** \brief Notifies the subscribed components of an incoming command
   *  \details The first component that handles the command reports its new state and the search stops.
   *  An unhandled command is logged as "Unknown command", even without Debug.
   *  \param Command Combination of the Name of the component and a command (like Pump1_On, Light1_Brightness)
   *  \param Data    Optional value, passed as a character array (can be parsed to int/float/boolean) */
  void commandEventTrigger(char *Command, char *Data);

  void refresh_FiveSec() override; ///< Reports every subscribed component
  // char *settingsToJSON();

protected:
  /** \brief Changes the Debug setting, plays a sound and logs the change
   *  \param DebugEnabled New value */
  void setDebug(bool DebugEnabled);

  char *getDebugText(); ///< Debug setting as text (uses ShortMessage)

  /** \brief Changes the Metric setting, plays a sound and logs the change
   *  \param MetricEnabled New value: true - metric units, false - imperial units */
  void setMetric(bool MetricEnabled);

  char *getMetricText(); ///< Metric setting as text (uses ShortMessage)

  Common_Web *CommandQueue[QueueDepth] = {}; ///< Components subscribed to external commands
  uint8_t CommandQueue_Count = 0;            ///< Number of items in CommandQueue
  bool RefreshAllRequested = false;          ///< Set when the Metric setting changes. Nothing in this module reads it
};