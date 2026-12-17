#include "PowerSensorV3.h"

PowerSensorV3::PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort)
    : Common(Name),
      PowerSensor(*SerialPort)
{
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
}

void PowerSensorV3::refresh_FiveSec()
{
  Voltage = PowerSensor.getVoltage();
  Current = PowerSensor.getCurrent();
  Power = PowerSensor.getPower();
  Energy = PowerSensor.getEnergy();
  Frequency = PowerSensor.getFrequency();
  PowerFactor = PowerSensor.getPowerFactor();
}

void PowerSensorV3::report()
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"P\":\"%s\",\"E\":\"%s\",\"V\":\"%s\",\"C\":\"%s\",\"F\":\"%s\",\"PF\":\"%s\"}}"),
             (PGM_P)Name,
             getPowerText(),
             getEnergyText(),
             getVoltageText(),
             getCurrentText(),
             getFrequencyText(),
             getPowerFactorText());
  logToSerials(LongMessage, true, 0);
}

char *PowerSensorV3::getPowerText() { return toText(Power); }
char *PowerSensorV3::getEnergyText() { return toText(Energy); }
char *PowerSensorV3::getVoltageText() { return toText(Voltage); }
char *PowerSensorV3::getCurrentText() { return toText(Current); }
char *PowerSensorV3::getFrequencyText() { return toText(Frequency); }
char *PowerSensorV3::getPowerFactorText() { return toText(PowerFactor); }
