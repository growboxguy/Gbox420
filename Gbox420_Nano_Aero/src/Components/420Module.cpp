/*! \file
 *  \brief     Implementation of the Module class, documented in 420Module.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "420Module.h"
#include "Sound.h"

Module::Module(const __FlashStringHelper *Name) : Common(Name) {}

void Module::runReport()
{
  for (uint8_t i = 0; i < ReportQueueItemCount; i++)
    ReportQueue[i]->report();
}

// Refresh queues

void Module::run1sec()
{
  for (uint8_t i = 0; i < RefreshQueueItemCount_Sec; i++)
    RefreshQueue_Sec[i]->refresh_Sec();
}

void Module::run5sec()
{
  for (uint8_t i = 0; i < RefreshQueueItemCount_FiveSec; i++)
    RefreshQueue_FiveSec[i]->refresh_FiveSec();
}

void Module::run1min()
{
  for (uint8_t i = 0; i < RefreshQueueItemCount_Minute; i++)
    RefreshQueue_Minute[i]->refresh_Minute();
}

// Queue subscriptions

void Module::addToQueue(Common **Queue, uint8_t &ItemCount, Common *Component, const __FlashStringHelper *ErrorText)
{
  if (ItemCount < QueueDepth)
    Queue[ItemCount++] = Component;
  else
    logToSerials(ErrorText, true, 0); // Queue full: increase QueueDepth in Settings.h
}

void Module::addToReportQueue(Common *Component)
{
  addToQueue(ReportQueue, ReportQueueItemCount, Component, F("Report OF"));
}

void Module::addToRefreshQueue_Sec(Common *Component)
{
  addToQueue(RefreshQueue_Sec, RefreshQueueItemCount_Sec, Component, F("Refresh 1s OF"));
}

void Module::addToRefreshQueue_FiveSec(Common *Component)
{
  addToQueue(RefreshQueue_FiveSec, RefreshQueueItemCount_FiveSec, Component, F("Refresh 5s OF"));
}

void Module::addToRefreshQueue_Minute(Common *Component)
{
  addToQueue(RefreshQueue_Minute, RefreshQueueItemCount_Minute, Component, F("Refresh 1m OF"));
}

// Settings

Sound *Module::getSoundObject()
{
  return SoundFeedback;
}

void Module::setDebug(bool DebugEnabled)
{
  if (DebugEnabled == Debug)
    return;

  Debug = DebugEnabled;
  if (SoundFeedback)
    SoundFeedback->playOnOffSound(Debug);
}

void Module::setMetric(bool MetricEnabled)
{
  if (MetricEnabled == Metric)
    return;

  Metric = MetricEnabled;
  if (SoundFeedback)
    SoundFeedback->playOnOffSound(Metric);
}