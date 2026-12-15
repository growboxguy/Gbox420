/*
  PZEM004T Library
  Author: Bonezegei (Jofel Batutay)
  Date : January 2025
  Updated: October 22, 2026
*/

#include "Bonezegei_PZEM004T.h"

Bonezegei_PZEM004T::Bonezegei_PZEM004T(Stream &serialPort, uint8_t addr) {
  _serial = &serialPort;
  _addr = addr;
  _voltage = 0.0;
  _current = 0.0;
  _power = 0.0;
  _energy = 0.0;
  _frequency = 0.0;
  _powerFactor = 0.0;
}

bool Bonezegei_PZEM004T::begin() {
  return read();
}

uint16_t Bonezegei_PZEM004T::calculateCRC(const uint8_t *buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t pos = 0; pos < len; pos++) {
    crc ^= (uint16_t)buf[pos];
    for (int i = 8; i != 0; i--) {
      if ((crc & 0x0001) != 0) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

bool Bonezegei_PZEM004T::read() {
  uint8_t req[8];
  req[0] = _addr;
  req[1] = 0x04; // Read Input Registers
  req[2] = 0x00; // Start Reg High
  req[3] = 0x00; // Start Reg Low
  req[4] = 0x00; // Reg Count High
  req[5] = 0x0A; // Reg Count Low (10 registers = 20 bytes)

  uint16_t crc = calculateCRC(req, 6);
  req[6] = crc & 0xFF;        // CRC Low
  req[7] = (crc >> 8) & 0xFF; // CRC High

  // Clear incoming buffer
  while (_serial->available()) {
    _serial->read();
  }

  _serial->write(req, 8);

  uint8_t response[25];
  unsigned long startTime = millis();
  uint8_t idx = 0;

  while (millis() - startTime < 1000) {
    if (_serial->available()) {
      response[idx++] = _serial->read();
      if (idx >= 25) break;
    }
  }

  if (idx < 25) return false;

  // Validate CRC
  uint16_t respCRC = (response[24] << 8) | response[23];
  if (calculateCRC(response, 23) != respCRC) return false;

  // Parse measurements
  uint16_t rawVoltage   = (response[3]  << 8) | response[4];
  uint32_t rawCurrent   = ((uint32_t)response[7] << 24) | ((uint32_t)response[8] << 16) | ((uint32_t)response[5] << 8) | response[6];
  uint32_t rawPower     = ((uint32_t)response[11] << 24) | ((uint32_t)response[12] << 16) | ((uint32_t)response[9] << 8) | response[10];
  uint32_t rawEnergy    = ((uint32_t)response[15] << 24) | ((uint32_t)response[16] << 16) | ((uint32_t)response[13] << 8) | response[14];
  uint16_t rawFreq      = (response[17] << 8) | response[18];
  uint16_t rawPF        = (response[19] << 8) | response[20];

  _voltage     = rawVoltage * 0.1f;
  _current     = rawCurrent * 0.001f;
  _power       = rawPower * 0.1f;
  _energy      = rawEnergy / 1000.0f; // Wh to kWh
  _frequency   = rawFreq * 0.1f;
  _powerFactor = rawPF * 0.01f;

  return true;
}

float Bonezegei_PZEM004T::getVoltage()     { return _voltage; }
float Bonezegei_PZEM004T::getCurrent()     { return _current; }
float Bonezegei_PZEM004T::getPower()       { return _power; }
float Bonezegei_PZEM004T::getEnergy()      { return _energy; }
float Bonezegei_PZEM004T::getFrequency()   { return _frequency; }
float Bonezegei_PZEM004T::getPowerFactor() { return _powerFactor; }

bool Bonezegei_PZEM004T::resetEnergy() {
  uint8_t req[4];
  req[0] = _addr;
  req[1] = 0x42; // Reset energy command
  uint16_t crc = calculateCRC(req, 2);
  req[2] = crc & 0xFF;
  req[3] = (crc >> 8) & 0xFF;

  _serial->write(req, 4);
  delay(100);
  return true;
}

bool Bonezegei_PZEM004T::setAddress(uint8_t newAddr) {
  uint8_t req[8];
  req[0] = _addr;
  req[1] = 0x41; // Set address command
  req[2] = 0x00;
  req[3] = 0x00;
  req[4] = 0x00;
  req[5] = newAddr;

  uint16_t crc = calculateCRC(req, 6);
  req[6] = crc & 0xFF;
  req[7] = (crc >> 8) & 0xFF;

  _serial->write(req, 8);
  _addr = newAddr;
  delay(100);
  return true;
}