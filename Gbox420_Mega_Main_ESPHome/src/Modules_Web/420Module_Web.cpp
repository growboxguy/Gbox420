/*! \file
 *  \brief     Implementation of the Module_Web class, documented in 420Module_Web.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 */

#include "420Module_Web.h"
#include "../Components_Web/Sound_Web.h"

Module_Web::Module_Web(const __FlashStringHelper *Name) : Common(Name), Module(Name)
{
}

void Module_Web::addToCommandQueue(Common_Web *Subscriber)
{
  if (CommandQueue_Count < QueueDepth)
    CommandQueue[CommandQueue_Count++] = Subscriber;
  else
    logToSerials(F("CommandQueue overflow!"), true, 0);
}

void Module_Web::commandEventTrigger(char *Command, char *Data)
{
  if (Command == nullptr || Command[0] == '\0')
    return;

  const bool hasData = (Data != nullptr) && (Data[0] != '\0');
  if (Debug)
  {
    snprintf_P(
        LongMessage,
        LongMessageLength,
        hasData ? PSTR("Command: %s = %s") : PSTR("Command: %s"),
        Command,
        hasData ? Data : "");
    logToSerials(LongMessage, true, 0);
  }
  for (uint8_t i = 0; i < CommandQueue_Count; i++)
  {
    if (CommandQueue[i]->commandEvent(Command, Data)) // True: the component recognized the command
    {
      CommandQueue[i]->report(); // Report the new state
      return;
    }
  }
  // Command not processed: Always logged, even without Debug: the full original text, including the component prefix
  snprintf_P(
      LongMessage,
      LongMessageLength,
      hasData ? PSTR("Unknown command: %s = %s") : PSTR("Unknown command: %s"),
      Command,
      hasData ? Data : "");
  logToSerials(LongMessage, true, 0);
}

void Module_Web::refresh_FiveSec()
{
  runReport();
}

// TODO - Make UI for it
/*
char *Module_Web::settingsToJSON()
{ ///< Converts the module settings into a JSON object and loads it into the LongMessage buffer
  memset(&LongMessage[0], 0, LongMessageLength);
  strcat_P(LongMessage, (PGM_P)F("{\"Settings\":{")); ///< Adds a curly bracket that needs to be closed at the end
  strcat_P(LongMessage, (PGM_P)F("\"Debug\":\""));
  strcat(LongMessage, toText(Debug));
  strcat_P(LongMessage, (PGM_P)F("\",\"Metric\":\""));
  strcat(LongMessage, toText(Metric));
  strcat_P(LongMessage, (PGM_P)F("\",\"Date\":\""));
  strcat(LongMessage, toText(*SerialReportDate));
  strcat_P(LongMessage, (PGM_P)F("\",\"Mem\":\""));
  strcat(LongMessage, toText(*SerialReportMemory));
  strcat_P(LongMessage, (PGM_P)F("\"}}")); ///< closing the curly brackets at the end of the JSON
  return LongMessage;
}

void Module_Web::settingsEvent_Command(__attribute__((unused)) char *Command, __attribute__((unused)) char *Data)
{
  // Settings
  if (strcmp_P(Command, (PGM_P)F("Debug")) == 0)
  {
    setDebug(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("Metric")) == 0)
  {
    setMetric(toBool(Data));
  }
  // Settings - Serial reporting
  else if (strcmp(Command, getSoundObject()->getName(F("E"), true)) == 0)
  {
    getSoundObject()->setSoundOnOff(toBool(Data));
  }
  else if (strcmp(Command, getSoundObject()->getName(F("EE"), true)) == 0)
  {
    getSoundObject()->playEE();
  }
}
*/

// Settings
void Module_Web::setDebug(bool DebugEnabled)
{
  if (DebugEnabled == Debug)
    return;

  Module::setDebug(DebugEnabled); // Sets Debug and plays the sound (if there is a Sound component)
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S debug %s"),
             (PGM_P)Name, toText_enabledDisabled(Debug));
  logToSerials(ShortMessage, true, 1);
}

char *Module_Web::getDebugText()
{
  return toText(Debug);
}

void Module_Web::setMetric(bool MetricEnabled)
{
  if (MetricEnabled == Metric)
    return;

  Module::setMetric(MetricEnabled); // Sets Metric and plays the sound
  RefreshAllRequested = true;
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S Metric %s"),
             (PGM_P)Name, toText_enabledDisabled(Metric));
  logToSerials(ShortMessage, true, 1);
}

char *Module_Web::getMetricText()
{
  return toText(Metric);
}