#pragma once

#include "420Common.h"
#include "../../Settings.h"
#include "../Helpers.h"

///< Common parent class of all modules

class Sound;

class Module : virtual public Common
{
public:
  Module(const __FlashStringHelper *Name); ///< constructor
  void runReport();                        ///< log all sensor readings to the Serial output
  void run1sec();
  void run5sec();
  void run1min();
  void addToReportQueue(Common *Component);          ///< Subscribing to the report queue: Calls the report() method
  void addToRefreshQueue_Sec(Common *Component);     ///< Subscribing to the 1 sec refresh queue: Calls the refresh_Sec() method
  void addToRefreshQueue_FiveSec(Common *Component); ///< Subscribing to the 5 sec refresh queue: Calls the refresh_FiveSec() method
  void addToRefreshQueue_Minute(Common *Component);  ///< Subscribing to the 1 minute refresh queue: Calls the refresh_Minute() method
  Sound *SoundFeedback = NULL;
  Sound *getSoundObject();
  bool *SerialReportDate;         ///< Enable/disable reporting the current time to the Serial output
  bool *SerialReportMemory;       ///< Enable/disable reporting the remaining free memory to the Serial output
  bool *SerialReportJSONFriendly; ///< Enable/disable sending Text formatted reports to the Serial output
  bool *SerialReportJSON;         ///< Enable/disable sending JSON formatted reports to the Serial output
  bool *SerialReportWireless;     ///< Enable/disable sending wireless package exchange reports to the Serial output
 
private:
protected:
  void setDebug(bool State);
  void setMetric(bool MetricEnabled);

  Common *ReportQueue[QueueDepth] = {}; ///< aggregate initializer: Same as initializing to null pointers
  Common *RefreshQueue_Sec[QueueDepth] = {};
  Common *RefreshQueue_FiveSec[QueueDepth] = {};
  Common *RefreshQueue_Minute[QueueDepth] = {};
  uint8_t ReportQueueItemCount = 0; ///< Tracking queue item count
  uint8_t RefreshQueueItemCount_Sec = 0;
  uint8_t RefreshQueueItemCount_FiveSec = 0;
  uint8_t RefreshQueueItemCount_Minute = 0;
};