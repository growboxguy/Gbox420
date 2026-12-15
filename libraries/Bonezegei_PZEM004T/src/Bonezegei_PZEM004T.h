/*
  PZEM004T Library
  Author: Bonezegei (Jofel Batutay)
  Date : January 2025
  Updated: October 22, 2026
*/

#ifndef _BONEZEGEI_PZEM004T_H_
#define _BONEZEGEI_PZEM004T_H_

#include <Arduino.h>

class Bonezegei_PZEM004T {
  public:
    Bonezegei_PZEM004T(Stream &serialPort, uint8_t addr = 0xF8);
    
    bool begin();
    bool read();

    float getVoltage();     // Volts (V)
    float getCurrent();     // Amperes (A)
    float getPower();       // Watts (W)
    float getEnergy();      // Kilowatt-hours (kWh)
    float getFrequency();   // Hertz (Hz)
    float getPowerFactor(); // Power Factor (0.00 - 1.00)

    bool resetEnergy();
    bool setAddress(uint8_t newAddr);

  private:
    Stream *_serial;
    uint8_t _addr;

    float _voltage;
    float _current;
    float _power;
    float _energy;
    float _frequency;
    float _powerFactor;

    uint16_t calculateCRC(const uint8_t *buf, uint16_t len);
    bool sendCommand(uint8_t cmd, uint16_t regAddr, uint16_t regVal);
};

#endif