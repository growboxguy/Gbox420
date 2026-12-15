#include "PowerSensorV3.h"

PowerSensorV3::PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort) : Common(Name), Parent(Parent)
{
  Sensor = new PZEM004Tv30(*SerialPort);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("PowerSensorV3 ready"), true, 3);
}

void PowerSensorV3::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  Voltage = Sensor->voltage();     ///< AC Voltage (V)
  Current = Sensor->current();     ///< Current (A)
  Power = Sensor->power();         ///< Actual power usage (W)
  Energy = Sensor->energy();       ///< Total power consumption (kWh)
  Frequency = Sensor->frequency(); ///< Frequency (hz)
  PowerFactor = Sensor->pf();      ///< Power factor
}

/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */
void PowerSensorV3::report()
{
  Common::report();
  Serial.print(F("\"P\":\""));
  Serial.print(getPowerText());
  Serial.print(F("\",\"E\":\""));
  Serial.print(getEnergyText());
  Serial.print(F("\",\"V\":\""));
  Serial.print(getVoltageText());
  Serial.print(F("\",\"C\":\""));
  Serial.print(getCurrentText());
  Serial.print(F("\",\"F\":\""));
  Serial.print(getFrequencyText());
  Serial.print(F("\",\"PF\":\""));
  Serial.print(getPowerFactorText());
  Serial.println(F("\"}"));
}

char *PowerSensorV3::getPowerText()
{
  return toText(Power);
}

char *PowerSensorV3::getEnergyText()
{
  return toText(Energy);
}

char *PowerSensorV3::getVoltageText()
{
  return toText(Voltage);
}

char *PowerSensorV3::getCurrentText()
{
  return toText(Current);
}

char *PowerSensorV3::getFrequencyText()
{
  return toText(Frequency);
}

char *PowerSensorV3::getPowerFactorText()
{
  return toText(PowerFactor);
}