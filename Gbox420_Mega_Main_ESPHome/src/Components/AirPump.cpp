#include "AirPump.h"
#include "Sound.h"

///< AirPump controller (2 speed)

AirPump::AirPump(const __FlashStringHelper *Name,
                 Module *Parent,
                 Settings::AirPumpSettings *DefaultSettings) ///< Original constructor
    : Common(Name),
      Parent(Parent),                ///< Initialize Parent in the constructor
      State(DefaultSettings->State), ///< Initialize reference to DefaultSettings->State
      Pin(DefaultSettings->Pin)      ///< Initialize reference to DefaultSettings->Pin
{
  pinMode(Pin, OUTPUT);
  digitalWrite(Pin, HIGH);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Minute(this);
  logToSerials(F("AirPump ready"), true, 3);
}

/**
 * @brief Report current state in a JSON format
 */
void AirPump::report()
{
  snprintf_P(ShortMessage, MaxShortTextLength,
             PSTR("{\"%S\":{\"S\":\"%s\"}}"),
             (PGM_P)Name,
             getStateText());
  logToSerials(ShortMessage, true, 0);
}

void AirPump::refresh_Minute()
{
  Common::refresh_Minute();
  checkStatus();
}

void AirPump::checkStatus()
{
  if (State) ///< True turns relay ON (LOW signal activates the Relay)
    digitalWrite(Pin, LOW);
  else
    digitalWrite(Pin, HIGH);
}

void AirPump::TurnOff()
{
  setState(false);
  checkStatus();
}

void AirPump::TurnOn()
{
  setState(true);
  checkStatus();
}

void AirPump::setState(bool NewState)
{
  State = NewState;
  checkStatus();
  Parent->getSoundObject()->playOnOffSound(State);
  logToSerials(getName(getStateText()), true, 1);
}

bool AirPump::getState()
{
  return State;
}

char *AirPump::getStateText()
{
  return toText(State);
}