#include "420Module_Web.h"
#include "../Components_Web/Sound_Web.h"

static char Logs[LogDepth][MaxWordLength]; ///< two dimensional array for storing log history displayed on the website (array of char arrays)

/**
 * @brief Constructor: creates an instance of the class
 */
Module_Web::Module_Web(const __FlashStringHelper *Name) : Common(Name), Module(Name)
{
  // logToSerials(F("Module_Web ready"), true, 3);
}

/**
 * @brief Subscribe to MQTT or ESP-link website commands  (Pressing a button, setting a value)
 */
void Module_Web::addToCommandQueue(Common_Web *Subscriber)
{
  if (QueueDepth > CommandQueue_Count)
    CommandQueue[CommandQueue_Count++] = Subscriber;
  else
    logToSerials(F("CommandQueue overflow!"), true, 0);
}

/**
 * @brief Notify subscribed components of a received MQTT/Website command
 */
void Module_Web::commandEventTrigger(char *Command, char *Data)
{
  logToSerials(&Command, false, 1);
  logToSerials(&Data, true, 2);
  bool NameMatchFound = false;
  for (int i = 0; i < CommandQueue_Count; i++)
  {
    NameMatchFound = CommandQueue[i]->commandEvent(Command, Data);
    if (NameMatchFound)
      break;
  }
  if (!NameMatchFound) ///< None of the subscribed component Names matched the command. Try processing it as a Module settings command.
    settingsEvent_Command(Command, Data);
}

void Module_Web::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  runReport();
}

void Module_Web::refresh_Minute()
{
  Common::refresh_Minute();
}

/**
 * @brief Adds a log entry to the top of the log and removes the oldest log entry
 */
void Module_Web::addToLog(const char *LongMessage, __attribute__((unused)) uint8_t Indent)
{ ///< adds a log entry that is displayed on the web interface
  logToSerials(&LongMessage, true, Indent);
  for (uint8_t i = LogDepth - 1; i > 0; i--)
  {                                       ///< Shift every log entry one up, dropping the oldest
    memset(&Logs[i], 0, sizeof(Logs[i])); ///< clear variable
    strncpy(Logs[i], Logs[i - 1], MaxWordLength);
  }
  memset(&Logs[0], 0, sizeof(Logs[0]));         ///< clear variable
  strncpy(Logs[0], LongMessage, MaxWordLength); ///< instert new log to [0]
}

/**
 * @brief Adds a log entry to the top of the log and removes the oldest log entry
 */
void Module_Web::addToLog(const __FlashStringHelper *LongMessage, __attribute__((unused)) uint8_t Indent)
{ ///< function overloading: same function name, different parameter type
  logToSerials(&LongMessage, true, Indent);
  for (uint8_t i = LogDepth - 1; i > 0; i--)
  {                                       ///< Shift every log entry one up, dropping the oldest
    memset(&Logs[i], 0, sizeof(Logs[i])); ///< clear variable
    strncpy(Logs[i], Logs[i - 1], MaxWordLength);
  }
  memset(&Logs[0], 0, sizeof(Logs[0]));                  ///< clear variable
  strncpy_P(Logs[0], (PGM_P)LongMessage, MaxWordLength); ///< instert new log to [0]
}

/**
 * @brief Converts the log entries to a JSON object
 * IncludeKey false: ["Log1","Log2","Log3",...,"LogN"],
 * IncludeKey true:  {"EventLog"\["Log1","Log2","Log3",...,"LogN"]}
 * Append false: Clear the LongMessage buffer before
 */
char *Module_Web::eventLogToJSON(bool IncludeKey, bool ClearBuffer)
{
  if (ClearBuffer)
  {
    memset(&LongMessage[0], 0, MaxLongTextLength);
  }
  if (IncludeKey)
  {
    strcat_P(LongMessage, (PGM_P)F("{\"EventLog\":")); ///< Adds a curly bracket that needs to be closed at the end
  }
  strcat_P(LongMessage, (PGM_P)F("["));
  for (int i = LogDepth - 1; i >= 0; i--)
  {
    strcat_P(LongMessage, (PGM_P)F("\""));
    strcat(LongMessage, Logs[i]);
    strcat_P(LongMessage, (PGM_P)F("\""));
    if (i > 0)
      strcat_P(LongMessage, (PGM_P)F(","));
  }
  LongMessage[strlen(LongMessage)] = ']';
  if (IncludeKey)
  {
    strcat_P(LongMessage, (PGM_P)F("}")); ///< closing curly bracket
  }
  return LongMessage;
}

/**
 * @brief Converts the module settings into a JSON object and loads it into the LongMessage buffer
 */
char *Module_Web::settingsToJSON()
{
  memset(&LongMessage[0], 0, MaxLongTextLength);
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
  else if (strcmp_P(Command, (PGM_P)F("Date")) == 0)
  {
    setSerialReportDate(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("Mem")) == 0)
  {
    setSerialReportMemory(toBool(Data));
  }  
  else if (strcmp(Command, getSoundObject()->getName(F("E"), true)) == 0)
  {
    getSoundObject()->setSoundOnOff(toBool(Data));
  }
  else if (strcmp(Command, getSoundObject()->getName(F("Ee"), true)) == 0)
  {
    getSoundObject()->playEE();
  }
}

///< Settings
void Module_Web::setDebug(bool DebugEnabled)
{
  Debug = DebugEnabled;
  if (Debug)
  {
    addToLog(F("Debug ON"));
  }
  else
  {
    addToLog(F("Debug OFF"));
  }
  getSoundObject()->playOnOffSound(Debug);
}

char *Module_Web::getDebugText()
{
  return toText(Debug);
}

void Module_Web::setMetric(bool MetricEnabled)
{
  if (MetricEnabled != Metric)
  { ///< if there was a change
    Metric = MetricEnabled;
    RefreshAllRequested = true;
  }
  if (Metric)
    addToLog(F("Using Metric units"));
  else
    addToLog(F("Using Imperial units"));
  getSoundObject()->playOnSound();
}

char *Module_Web::getMetricText()
{
  return toText(Metric);
}

Sound_Web *Module_Web::getSoundObject()
{
  return SoundFeedback;
}