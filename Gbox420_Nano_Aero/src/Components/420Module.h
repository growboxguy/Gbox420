/*! \file
 *  \brief     Common parent class of all modules
 *  \details   A module keeps queues of components and calls their report and refresh functions.
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#pragma once

#include "420Common.h"

class Sound; ///< Forward declaration, avoids a circular include

/**
  \brief Common parent class of all modules
  \details A module holds queues of components and calls their report and refresh functions.
  Components subscribe to the queues they need, usually in their constructor.
  The queue size is set by QueueDepth in Settings.h
*/
class Module : virtual public Common
{
public:
  /** \brief Constructs a module
   *  \param Name Name of the module, stored in flash: F("..") */
  Module(const __FlashStringHelper *Name);

  /** \brief Calls report() on every subscribed component */
  void runReport();

  /** \brief Calls refresh_Sec() on every subscribed component */
  void run1sec();

  /** \brief Calls refresh_FiveSec() on every subscribed component */
  void run5sec();

  /** \brief Calls refresh_Minute() on every subscribed component */
  void run1min();

  /** \name Queue subscriptions
   *  A component can be added to every queue it needs. When a queue is full an error is logged and the component is not added.
   *  \{
   */
  /** \brief Subscribes a component to report() calls
   *  \param Component The component to add */
  void addToReportQueue(Common *Component);

  /** \brief Subscribes a component to refresh_Sec() calls
   *  \param Component The component to add */
  void addToRefreshQueue_Sec(Common *Component);

  /** \brief Subscribes a component to refresh_FiveSec() calls
   *  \param Component The component to add */
  void addToRefreshQueue_FiveSec(Common *Component);

  /** \brief Subscribes a component to refresh_Minute() calls
   *  \param Component The component to add */
  void addToRefreshQueue_Minute(Common *Component);
  /** \} */

  Sound *SoundFeedback = nullptr; ///< Set by the Sound component, stays nullptr without one

  /** \brief Returns the Sound component, or nullptr without one */
  Sound *getSoundObject();

  bool *SerialReportDate = nullptr;         ///< Report the current time to the Serial output
  bool *SerialReportMemory = nullptr;       ///< Report the remaining free memory to the Serial output
  bool *SerialReportJSONFriendly = nullptr; ///< Send text formatted reports to the Serial output
  bool *SerialReportJSON = nullptr;         ///< Send JSON formatted reports to the Serial output
  bool *SerialReportWireless = nullptr;     ///< Report wireless package exchanges to the Serial output

protected:
  /** \brief Changes the Debug setting, plays an on/off sound when it changed
   *  \param DebugEnabled New value */
  void setDebug(bool DebugEnabled);

  /** \brief Changes the Metric setting, plays an on/off sound when it changed
   *  \param MetricEnabled New value: true - metric units, false - imperial units */
  void setMetric(bool MetricEnabled);

  Common *ReportQueue[QueueDepth] = {}; ///< Components called by runReport(). {} initializes every item to a null pointer
  Common *RefreshQueue_Sec[QueueDepth] = {};       ///< Components called by run1sec()
  Common *RefreshQueue_FiveSec[QueueDepth] = {};   ///< Components called by run5sec()
  Common *RefreshQueue_Minute[QueueDepth] = {};    ///< Components called by run1min()
  uint8_t ReportQueueItemCount = 0;                ///< Number of items in ReportQueue
  uint8_t RefreshQueueItemCount_Sec = 0;           ///< Number of items in RefreshQueue_Sec
  uint8_t RefreshQueueItemCount_FiveSec = 0;       ///< Number of items in RefreshQueue_FiveSec
  uint8_t RefreshQueueItemCount_Minute = 0;        ///< Number of items in RefreshQueue_Minute

private:
  /** \brief Adds a component to a queue
   *  \param Queue     The queue to add to
   *  \param ItemCount Number of items in the queue, incremented when the component was added
   *  \param Component The component to add
   *  \param ErrorText Logged when the queue is full */
  void addToQueue(Common **Queue, uint8_t &ItemCount, Common *Component, const __FlashStringHelper *ErrorText);
};