/*! \file
 *  \brief     Implementation of the PowerSensorV3 class, documented in PowerSensorV3.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "PowerSensorV3.h"

PowerSensorV3::PowerSensorV3(const __FlashStringHelper *Name, Module *Parent, HardwareSerial *SerialPort)
    : Common(Name),
      PowerSensor(*SerialPort) // add a second argument for a specific address, e.g. (*SerialPort, 0x01)
{
  SerialPort->begin(9600);
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
}

void PowerSensorV3::refresh_FiveSec()
{
  // Probe with a single read (fetches all 6 readings). The PZEM is powered by the mains it measures, so no voltage means
  // no answer (or nothing to measure) and the other five reads would only wait for timeouts.
  if (!PowerSensor.read())
  {
    Voltage = Current = Power = Frequency = PowerFactor = NAN; // Energy keeps its last total
    return;
  }
  Voltage = PowerSensor.getVoltage();
  Current = PowerSensor.getCurrent();
  Power = PowerSensor.getPower();
  Energy = PowerSensor.getEnergy();
  Frequency = PowerSensor.getFrequency();
  PowerFactor = PowerSensor.getPowerFactor();
}

void PowerSensorV3::report()
{
  // The get...Text() functions all return ShortMessage: passing several of them to one snprintf() would print the
  // last value six times. Each value is converted and copied into LongMessage before the next conversion.
  snprintf_P(LongMessage, LongMessageLength, PSTR("{\"%S\":{\"P\":\"%s\""), (PGM_P)Name, getPowerText());
  appendField(F("E"), getEnergyText());
  appendField(F("V"), getVoltageText());
  appendField(F("C"), getCurrentText());
  appendField(F("F"), getFrequencyText());
  appendField(F("PF"), getPowerFactorText());
  strlcat_P(LongMessage, PSTR("}}"), LongMessageLength);
  logToSerials(LongMessage, true, 0);
}

char *PowerSensorV3::getPowerText() { return toText(Power); }
char *PowerSensorV3::getEnergyText() { return toText(Energy); }
char *PowerSensorV3::getVoltageText() { return toText(Voltage); }
char *PowerSensorV3::getCurrentText() { return toText(Current); }
char *PowerSensorV3::getFrequencyText() { return toText(Frequency); }
char *PowerSensorV3::getPowerFactorText() { return toText(PowerFactor); }