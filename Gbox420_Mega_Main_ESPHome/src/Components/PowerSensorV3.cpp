#include "PowerSensorV3.h"

PowerSensorV3::PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort) : Common(Name), Parent(Parent)
{
  Sensor = new Bonezegei_PZEM004T(*SerialPort);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  logToSerials(F("PowerSensorV3 ready"), true, 3);
}

void PowerSensorV3::refresh_FiveSec()
{
  Common::refresh_FiveSec();
  Voltage = Sensor->getVoltage();     ///< AC Voltage (V)
  Current = Sensor->getCurrent();     ///< Current (A)
  Power = Sensor->getPower();         ///< Actual power usage (W)
  Energy = Sensor->getEnergy();       ///< Total power consumption (kWh)
  Frequency = Sensor->getFrequency(); ///< Frequency (hz)
  PowerFactor = Sensor->getPowerFactor();      ///< Power factor
}

/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */
void PowerSensorV3::report()
{
  Common::report();
  ArduinoSerial.print(F("\"P\":\""));
  ArduinoSerial.print(getPowerText());
  ArduinoSerial.print(F("\",\"E\":\""));
  ArduinoSerial.print(getEnergyText());
  ArduinoSerial.print(F("\",\"V\":\""));
  ArduinoSerial.print(getVoltageText());
  ArduinoSerial.print(F("\",\"C\":\""));
  ArduinoSerial.print(getCurrentText());
  ArduinoSerial.print(F("\",\"F\":\""));
  ArduinoSerial.print(getFrequencyText());
  ArduinoSerial.print(F("\",\"PF\":\""));
  ArduinoSerial.print(getPowerFactorText());
  ArduinoSerial.println(F("\"}}"));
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