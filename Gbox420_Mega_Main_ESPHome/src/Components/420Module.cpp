#include "420Module.h"
#include "Sound.h"

Module::Module(const __FlashStringHelper *Name) : Common(Name)
{
}

/**
 * @brief Reports sensor readings to the Serial output (Arduino and ESP) or to the LongMessage buffer
 * @param ForceRun Send a report instantly, even when regular reports are disabled
 * @param ClearBuffer Flush the LongMessage buffer before starting to report
 * @param KeepBuffer Stores the full JSON report in the LongMessage buffer - Only use this on the Mega2560 where LongMessage is large enough to store a complete report (Can be up to 1024kB)
 * @param JSONToBufferOnly Do not print anything on the serial output, only fill the LongMessage buffer with the JSON report
 */
void Module::runReport()
{
  for (int i = 0; i < ReportQueueItemCount; i++)
  {
    ReportQueue[i]->report();
    delay(100);
  }
}

///< Refresh queues: Refresh components inside the Module

void Module::run1sec()
{
  /* if (Debug)
   {
     logToSerials(F("1sec"), true, 1);
   } */
  for (int i = 0; i < RefreshQueueItemCount_Sec; i++)
  {
    RefreshQueue_Sec[i]->refresh_Sec();
  }
}

void Module::run5sec()
{
  /* if (Debug)
    logToSerials(F("5sec"), true, 1); */
  for (int i = 0; i < RefreshQueueItemCount_FiveSec; i++)
  {
    RefreshQueue_FiveSec[i]->refresh_FiveSec();
  }
}

void Module::run1min()
{
  /*  if (Debug)
     logToSerials(F("1min"), true, 1); */
  for (int i = 0; i < RefreshQueueItemCount_Minute; i++)
  {
    RefreshQueue_Minute[i]->refresh_Minute();
  }
}

Sound *Module::getSoundObject()
{
  return SoundFeedback;
}

///< Queue subscriptions: When a component needs to get refreshed at certain intervals it subscribes to one or more refresh queues using these methods

void Module::addToReportQueue(Common *Component)
{
  if (QueueDepth > ReportQueueItemCount)
    ReportQueue[ReportQueueItemCount++] = Component;
  else
    logToSerials(F("Report OF"), true, 0); ///< Too many components are added to the queue, increase "QueueDepth" variable in Settings.h , or shift components to a different queue
}

void Module::addToRefreshQueue_Sec(Common *Component)
{
  if (QueueDepth > RefreshQueueItemCount_Sec)
    RefreshQueue_Sec[RefreshQueueItemCount_Sec++] = Component;
  else
    logToSerials(F("Refresh 1s OF"), true, 0);
}

void Module::addToRefreshQueue_FiveSec(Common *Component)
{
  if (QueueDepth > RefreshQueueItemCount_FiveSec)
    RefreshQueue_FiveSec[RefreshQueueItemCount_FiveSec++] = Component;
  else
    logToSerials(F("Refresh 5s OF"), true, 0);
}

void Module::addToRefreshQueue_Minute(Common *Component)
{
  if (QueueDepth > RefreshQueueItemCount_Minute)
    RefreshQueue_Minute[RefreshQueueItemCount_Minute++] = Component;
  else
    logToSerials(F("Refresh 1m OF"), true, 0);
}

///< Settings
void Module::setDebug(bool DebugEnabled)
{
  if (DebugEnabled != Debug)
  {
    Debug = DebugEnabled;
    getSoundObject()->playOnOffSound(Debug);
  }
}

void Module::setMetric(bool MetricEnabled)
{
  if (MetricEnabled != Metric)
  { // if there was a change
    Metric = MetricEnabled;
    getSoundObject()->playOnOffSound(Metric);
  }
}
