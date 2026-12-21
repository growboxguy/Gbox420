/*! \file
 *  \brief     Extends the Module class with command handling for ESPHome and Home Assistant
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
  \brief Extends the Module class with command handling for ESPHome and Home Assistant
  \details Components subscribe to external commands with addToCommandQueue().
           commandEventTrigger() forwards incoming commands to them.
*/
class Module_Web : virtual public Common_Web, virtual public Module
{
public:
  /** \brief Constructor
   *  \param Name Name of the module, stored in flash: F("..") */
  Module_Web(const __FlashStringHelper *Name);

  /** \brief Subscribes a component to external commands from ESPHome and Home Assistant
   *  \details The subscriber's commandEvent() method is called for each incoming command.
   *           When the queue is full an error is logged and the subscriber is not added.
   *  \param Subscriber The component to notify of incoming commands */
  void addToCommandQueue(Common_Web *Subscriber);

  /**
   * \brief Dispatches an incoming command to the subscribed components
   * \details Components are asked in subscription order. The first component that recognizes the
   *  command handles it, reports its new state, and the search stops.
   *  With Debug enabled every received command is logged. An unhandled command is always logged
   *  as "Unknown command", even without Debug.
   *
   * \param Command Component name and command combined (like Pump1_On, Light1_Brightness).
   *                Must not be nullptr or empty.
   * \param Data    Optional value as a character array (can be parsed to int/float/boolean).
   *                May be nullptr or empty if the command has no value.
   *
   * \return true  A component recognized and processed the command (its state was reported)
   * \return false The command was nullptr/empty, or no component recognized it
   *               (the latter is logged as "Unknown command")
   */
  bool commandEventTrigger(char *Command, char *Data);

  void refresh_FiveSec() override; ///< Reports every subscribed component
  // char *settingsToJSON();

protected:
  /** \brief Changes the Debug setting, plays a sound and logs the change
   *  \param DebugEnabled New value */
  void setDebug(bool DebugEnabled);

  /** \brief Gets the Debug setting as text
   *  \return "1" or "0", stored in ShortMessage */
  char *getDebugText();

  /** \brief Changes the Metric setting, plays a sound and logs the change
   *  \param MetricEnabled New value: true - metric units, false - imperial units */
  void setMetric(bool MetricEnabled);

  /** \brief Gets the Metric setting as text
   *  \return "1" or "0", stored in ShortMessage */
  char *getMetricText();

  Common_Web *CommandQueue[QueueDepth] = {}; ///< Components subscribed to external commands
  uint8_t CommandQueue_Count = 0;            ///< Number of items in CommandQueue
};