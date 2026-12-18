#pragma once

///< This class represents a complete MainModule with all of its components
///< Responsible for setting up each module, updating their statuses and reporting it

#include "420Module_Web.h"
#include "RF24.h"

// forward declaration of classes
class Sound_Web;
class Lights_Web;
class Fan_Web;
class AirPump_Web;
// class PowerSensor;  ///< For PZEM004T V1.0 or PZEM004T V2.0
class PowerSensorV3; ///< Only for PZEM004T V3.0
class LightSensor_Web;
class DHTSensor;
class HempyModule_Web;
class AeroModule_Web;
class ReservoirModule_Web;

class MainModule : virtual public Common_Web, virtual public Module_Web
{
public:
  MainModule(const __FlashStringHelper *Name, Settings::MainModuleSettings *DefaultSettings, RF24 *Wireless); ///< constructor
  RF24 *Wireless = nullptr;                                                                                   ///< Pointer to NRF24L01 wireless transmitter
  Sound_Web *Sound1 = nullptr;                                                                                ///< Pointer to a Piezo speaker - sound feedback
  Fan_Web *FanI = nullptr;                                                                                    ///< Internal fan
  Fan_Web *FanE = nullptr;                                                                                    ///< Exhaust fan
  AirPump_Web *Ap1 = nullptr;                                                                                 ///< Air pump
  Lights_Web *Lt1 = nullptr;                                                                                  ///< Pointer to a Light assembly No1
  Lights_Web *Lt2 = nullptr;                                                                                  ///< Pointer to a Light assembly No2
  LightSensor_Web *Ls1 = nullptr;                                                                             ///< Pointer to a Light Sensor object measuring light intensity in the grow box
  // PowerSensor_Web *Pow1 = nullptr;   ///< For PZEM004T V1.0 or PZEM004T V2.0
  PowerSensorV3 *Pow1 = nullptr;                   ///< Only for PZEM004T V3.0
  DHTSensor *DHT1 = nullptr;                       ///< Pointer to a Digital Humidity Sensor object measuring the internal temperature of the grow box
  AeroModule_Web *AeroModule1 = nullptr;           ///< Represents the website controls and feedback for a AeroModule
  ReservoirModule_Web *ReservoirModule1 = nullptr; ///< Represents the website controls and feedback for a ReservoirModule
  HempyModule_Web *HempyModule1 = nullptr;         ///< Represents the website controls and feedback for a HempyModule
  bool commandEvent(char *Command, char *Data) override;
  void report() override;
  bool getDayMode(); ///< Returns true if the lights are on or daylight is detected
  char *getDayModeText();
  void runAll();                                  ///< Refreshes all components and sends their status to the Serial outputrefresh_Minute
  bool waitForAckPayload(uint8_t TimeoutMs = 50); ///< After a wireless write(): waits until the ack payload can be read, returns false on timeout
};
