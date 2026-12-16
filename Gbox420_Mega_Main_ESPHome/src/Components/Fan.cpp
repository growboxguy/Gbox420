#include "Fan.h"
#include "Sound.h"

///< Fan controller (2 speed)

Fan::Fan(const __FlashStringHelper *Name,
         Module *Parent,
         Settings::FanSettings *DefaultSettings) ///< Original constructor
    : Common(Name),
      Parent(Parent),                        ///< Initialize Parent in the constructor
      State(DefaultSettings->State),         ///< Initialize reference to DefaultSettings->State
      HighSpeed(DefaultSettings->HighSpeed), ///< Initialize reference to DefaultSettings->HighSpeed
      OnOffPin(DefaultSettings->OnOffPin),   ///< Initialize reference to DefaultSettings->OnOffPin
      SpeedPin(DefaultSettings->SpeedPin)    ///< Initialize reference to DefaultSettings->SpeedPin
{
  pinMode(OnOffPin, OUTPUT);
  digitalWrite(OnOffPin, HIGH); ///< Turn relay off initially
  pinMode(SpeedPin, OUTPUT);
  digitalWrite(SpeedPin, HIGH); ///< Turn relay off initially
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Minute(this);
  logToSerials(F("Fan ready"), true, 3);
}

void Fan::refresh_Minute()
{
  Common::refresh_Minute();
  checkFanStatus();
}

/**
 * @brief Report current state in a JSON format to the serial output
 */
void Fan::report()
{
  snprintf_P(ShortMessage, MaxShortTextLength,
             PSTR("{\"%S\":{\"S\":\"%s\"}}"),
             (PGM_P)Name,
             fanSpeed());
  logToSerials(ShortMessage, true, 0); // newline terminates this component's JSON line
}

void Fan::checkFanStatus()
{
  if (State) ///< True turns relay ON (LOW signal activates the Relay)
    digitalWrite(OnOffPin, LOW);
  else
    digitalWrite(OnOffPin, HIGH);
  if (HighSpeed)
    digitalWrite(SpeedPin, LOW);
  else
    digitalWrite(SpeedPin, HIGH);
}

void Fan::TurnOff()
{
  State = false;
  HighSpeed = false;
  checkFanStatus();
  logToSerials(getName(fanSpeedText()), true, 1);
  Parent->getSoundObject()->playOffSound();
}

void Fan::SetLowSpeed()
{
  State = true;
  HighSpeed = false;
  checkFanStatus();
  logToSerials(getName(fanSpeedText()), true, 1);
  Parent->getSoundObject()->playOnSound();
}

void Fan::SetHighSpeed()
{
  State = true;
  HighSpeed = true;
  checkFanStatus();
  logToSerials(getName(fanSpeedText()), true, 1);
  Parent->getSoundObject()->playOnSound();
}

uint8_t Fan::fanSpeed()
{
  if (!State)
    return 0;
  else if (HighSpeed)
    return 2;
  else
    return 1;
}

char *Fan::fanSpeedText()
{
  if (!State)
    return (char *)"0";
  else if (HighSpeed)
    return (char *)"2";
  else
    return (char *)"1";
}

// //WebServer.setArgBoolean(F("AutoIFan"),GBox -> ModuleSettings -> AutomaticIFan);
// //WebServer.setArgString(F("IFanSwitchTemp"), toText(GBox -> ModuleSettings -> IFanSwitchTemp));
// //WebServer.setArgBoolean(F("AutoEFan"), GBox -> ModuleSettings -> AutomaticEFan);
// //WebServer.setArgString(F("EFanHighHumid"), toText(GBox -> ModuleSettings -> EFanHighHumid));
// //WebServer.setArgString(F("EFanLowHumid"), toText(GBox -> ModuleSettings -> EFanLowHumid));
// //WebServer.setArgString(F("EFanOffHumid"), toText(GBox -> ModuleSettings -> EFanOffHumid));