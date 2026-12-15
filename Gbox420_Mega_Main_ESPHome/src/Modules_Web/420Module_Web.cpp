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
 * @brief Subscribe to the ESP-link website load event
 */
void Module_Web::addToWebsiteQueue_Load(Common_Web *Subscriber)
{
  if (QueueDepth > WebsiteQueue_Load_Count)
    WebsiteQueue_Load[WebsiteQueue_Load_Count++] = Subscriber;
  else
    logToSerials(F("WebsiteQueue_Load overflow!"), true, 0);
}

/**
 * @brief Subscribe to the ESP-link website refresh event
 */
void Module_Web::addToWebsiteQueue_Refresh(Common_Web *Subscriber)
{
  if (QueueDepth > WebsiteQueue_Refresh_Count)
    WebsiteQueue_Refresh[WebsiteQueue_Refresh_Count++] = Subscriber;
  else
    logToSerials(F("WebsiteQueue_Refresh overflow!"), true, 0);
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
 * @brief Notify subscribed components of a website load event
 */
void Module_Web::websiteLoadEventTrigger(char *Url)
{ ///< called when website is loaded. Runs through all components that subscribed for this event
  for (int i = 0; i < WebsiteQueue_Load_Count; i++)
  {
    WebsiteQueue_Load[i]->websiteEvent_Load(Url);
  }
}

/**
 * @brief Notify subscribed components of a website refresh event
 */
void Module_Web::websiteRefreshEventTrigger(char *Url)
{ ///< called when website is refreshed.
  for (int i = 0; i < WebsiteQueue_Refresh_Count; i++)
  {
    WebsiteQueue_Refresh[i]->websiteEvent_Refresh(Url);
  }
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
  strcat_P(LongMessage, (PGM_P)F("\",\"JSON\":\""));
  strcat(LongMessage, toText(*SerialReportJSON));
  strcat_P(LongMessage, (PGM_P)F("\",\"JSONF\":\""));
  strcat(LongMessage, toText(*SerialReportJSONFriendly));
  strcat_P(LongMessage, (PGM_P)F("\",\"Wire\":\""));
  strcat(LongMessage, toText(*SerialReportWireless));
  strcat_P(LongMessage, (PGM_P)F("\",\"Sheets\":\""));
  strcat(LongMessage, toText(*ReportToGoogleSheets));
  // strcat_P(LongMessage, (PGM_P)F("\",\"HA\":\""));
  // strcat(LongMessage, toText(*ReportToHomeAssistant));
  strcat_P(LongMessage, (PGM_P)F("\",\"SheetsF\":\""));
  strcat(LongMessage, toText(*SheetsReportingFrequency));
  strcat_P(LongMessage, (PGM_P)F("\",\"Relay\":\""));
  // strcat(LongMessage, PushingBoxLogRelayID);
  strcat_P(LongMessage, (PGM_P)F("\",\"MQTT\":\""));
  strcat(LongMessage, toText(*ReportToMqtt));
  strcat_P(LongMessage, (PGM_P)F("\",\"MQTTF\":\""));
  // strcat(LongMessage, toText(*MQTTReportFrequency));
  strcat_P(LongMessage, (PGM_P)F("\",\"MPT\":\""));
  // trcat(LongMessage, MqttPubTopic);
  strcat_P(LongMessage, (PGM_P)F("\",\"MST\":\""));
  // strcat(LongMessage, MqttSubTopic);
  strcat_P(LongMessage, (PGM_P)F("\",\"MLT\":\""));
  // rcat(LongMessage, MqttLwtTopic);
  strcat_P(LongMessage, (PGM_P)F("\",\"MLM\":\""));
  // strcat(LongMessage, MqttLwtMessage);
  strcat_P(LongMessage, (PGM_P)F("\"}}")); ///< closing the curly brackets at the end of the JSON
  return LongMessage;
}

///< ESP-link web interface functions
void Module_Web::settingsEvent_Load(__attribute__((unused)) char *Url)
{
  // WebServer.setArgInt(F("Debug"), Debug);
  // WebServer.setArgInt(F("Metric"), Metric);
  // WebServer.setArgInt(F("Date"), *SerialReportDate);
  // WebServer.setArgInt(F("Mem"), *SerialReportMemory);
  // WebServer.setArgInt(F("JSON"), *SerialReportJSON);
  // WebServer.setArgInt(F("JSONF"), *SerialReportJSONFriendly);
  // WebServer.setArgInt(F("Wire"), *SerialReportWireless);
  // WebServer.setArgBoolean(F("Sheets"), *ReportToGoogleSheets);
  // WebServer.setArgInt(F("SheetsF"), *SheetsReportingFrequency);
  // WebServer.setArgString(F("Relay"), PushingBoxLogRelayID);
  // WebServer.setArgBoolean(F("MQTT"), *ReportToMqtt);
  // WebServer.setArgInt(F("MQTTF"), *MQTTReportFrequency);
  // WebServer.setArgString(F("MPT"), MqttPubTopic);
  // WebServer.setArgString(F("MST"), MqttSubTopic);
  // WebServer.setArgString(F("MLT"), MqttLwtTopic);
  // WebServer.setArgString(F("MLM"), MqttLwtMessage);
  // WebServer.setArgInt(getSoundObject()->getName(F("E"), true), getSoundObject()->getEnabledState());
}

void Module_Web::settingsEvent_Refresh(__attribute__((unused)) char *Url) ///< called when website is refreshed.
{
  // WebServer.setArgString(F("Time"), getFormattedTime(false));  ///< Current time
  // WebServer.setArgJson(F("Log"), eventLogToJSON(false, true)); ///< Last events that happened in JSON format
}

/**
 * @brief Process commands received from the ESP-link /Settings.html website
 */

void Module_Web::settingsEvent_Command(__attribute__((unused)) char *Command, __attribute__((unused)) char *Data)
{
  // Report triggers
  if (strcmp_P(Command, (PGM_P)F("SheetsRep")) == 0)
  {
    ReportToGoogleSheetsRequested = true; ///< just signal that a report should be sent, do not actually run it: Takes too long from an interrupt
    addToLog(F("Reporting to Sheets"), false);
    getSoundObject()->playOnSound();
  }
  else if (strcmp_P(Command, (PGM_P)F("SerialRep")) == 0)
  {
    ConsoleReportRequested = true;
    addToLog(F("Reporting to Serial"), false);
    getSoundObject()->playOnSound();
  }
  else if (strcmp_P(Command, (PGM_P)F("MQTTRep")) == 0)
  {
    MQTTReportRequested = true;
    addToLog(F("Reporting to MQTT"), false);
    getSoundObject()->playOnSound();
  }
  else if (strcmp_P(Command, (PGM_P)F("Refresh")) == 0) ///< Website signals to refresh all sensor readings
  {
    RefreshAllRequested = true;
    addToLog(F("Refreshing"), false);
    getSoundObject()->playOnSound();
  }
  // Settings
  else if (strcmp_P(Command, (PGM_P)F("Debug")) == 0)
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
  else if (strcmp_P(Command, (PGM_P)F("JSON")) == 0)
  {
    setSerialReportJSON(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("JSONF")) == 0)
  {
    setSerialReportJSONFriendly(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("Wire")) == 0)
  {
    setSerialReportWireless(toBool(Data));
  }
  // Settings - Google Sheets
  else if (strcmp_P(Command, (PGM_P)F("Sheets")) == 0)
  {
    setSheetsReportingOnOff(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("SheetsF")) == 0)
  {
    setSheetsReportingFrequency(toInt(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("Relay")) == 0)
  {
    // setPushingBoxLogRelayID(Data);
  }
  // Settings - MQTT
  else if (strcmp_P(Command, (PGM_P)F("MQTT")) == 0)
  {
    setMQTTReportingOnOff(toBool(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("MQTTF")) == 0)
  {
    setMQTTReportingFrequency(toInt(Data));
  }
  else if (strcmp_P(Command, (PGM_P)F("MPT")) == 0)
  {
    ; // setMqttPublishTopic(Data);
  }
  else if (strcmp_P(Command, (PGM_P)F("MST")) == 0)
  {
    ; // setMqttSubscribeTopic(Data);
  }
  else if (strcmp_P(Command, (PGM_P)F("MLT")) == 0)
  {
    ; // setMQTTLWTTopic(Data);
  }
  else if (strcmp_P(Command, (PGM_P)F("MLM")) == 0)
  {
    // setMQTTLWTMessage(Data);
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