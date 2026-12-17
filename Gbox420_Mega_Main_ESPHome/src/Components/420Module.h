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
  Module(const __FlashStringHelper *Name);
 
  void runReport(); ///< Calls report() on every subscribed component
  void run1sec();   ///< Calls refresh_Sec() on every subscribed component
  void run5sec();   ///< Calls refresh_FiveSec() on every subscribed component
  void run1min();   ///< Calls refresh_Minute() on every subscribed component
 
  void addToReportQueue(Common *Component);
  void addToRefreshQueue_Sec(Common *Component);
  void addToRefreshQueue_FiveSec(Common *Component);
  void addToRefreshQueue_Minute(Common *Component);
 
  Sound *SoundFeedback = nullptr; ///< Set by the Sound component, stays nullptr without one
  Sound *getSoundObject();
 
  bool *SerialReportDate = nullptr;         ///< Report the current time to the Serial output
  bool *SerialReportMemory = nullptr;       ///< Report the remaining free memory to the Serial output
  bool *SerialReportJSONFriendly = nullptr; ///< Send text formatted reports to the Serial output
  bool *SerialReportJSON = nullptr;         ///< Send JSON formatted reports to the Serial output
  bool *SerialReportWireless = nullptr;     ///< Report wireless package exchanges to the Serial output
 
protected:
  void setDebug(bool DebugEnabled);
  void setMetric(bool MetricEnabled);
 
  Common *ReportQueue[QueueDepth] = {}; ///< {} initializes every item to a null pointer
  Common *RefreshQueue_Sec[QueueDepth] = {};
  Common *RefreshQueue_FiveSec[QueueDepth] = {};
  Common *RefreshQueue_Minute[QueueDepth] = {};
  uint8_t ReportQueueItemCount = 0; ///< Number of items in each queue
  uint8_t RefreshQueueItemCount_Sec = 0;
  uint8_t RefreshQueueItemCount_FiveSec = 0;
  uint8_t RefreshQueueItemCount_Minute = 0;
 
private:
  void addToQueue(Common **Queue, uint8_t &ItemCount, Common *Component, const __FlashStringHelper *ErrorText);
};
 