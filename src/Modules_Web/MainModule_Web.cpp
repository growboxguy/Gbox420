/*! \file
 *  \brief     Implementation of the MainModule class, documented in MainModule_Web.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#include "MainModule_Web.h"
#include "HempyModule_Web.h"
#include "AeroModule_Web.h"
#include "ReservoirModule_Web.h"
#include "../Components_Web/Sound_Web.h"
#include "../Components/DHTSensor.h"
#include "../Components_Web/Lights_Web.h"
#include "../Components/LightSensor.h"
#include "../Components_Web/Fan_Web.h"
#include "../Components_Web/AirPump_Web.h"
// #include "../Components/PowerSensor.h"  // For PZEM004T V1.0 or PZEM004T V2.0
#include "../Components/PowerSensorV3.h" // Only for PZEM004T V3.0

MainModule::MainModule(const __FlashStringHelper *Name, Settings::MainModuleSettings *DefaultSettings, RF24 *Wireless)
    : Common(Name), Common_Web(Name), Module(Name), Module_Web(Name)
{
  SerialReportDate = &DefaultSettings->SerialReportDate;
  SerialReportMemory = &DefaultSettings->SerialReportMemory;

  this->Wireless = Wireless;
  Sound1 = new Sound_Web(F("Sound1"), this, &ModuleSettings->Sound1); // Passing ModuleSettings members as references: Changes get written back to ModuleSettings and saved to EEPROM. The Sound constructor also sets SoundFeedback, used by the child objects
  Fan1 = new Fan_Web(F("Fan1"), this, &ModuleSettings->Fan1);         // Flowering tent - single-speed internal fan
  Fan2 = new Fan_Web(F("Fan2"), this, &ModuleSettings->Fan2);         // Vegetative tent - single-speed internal fan
  FanE = new Fan_Web(F("FanE"), this, &ModuleSettings->FanE);         // Exhaust fan - two-speed
  Ap1 = new AirPump_Web(F("Ap1"), this, &ModuleSettings->Ap1);        // Air pump
  Lt1 = new Lights_Web(F("Lt1"), this, &ModuleSettings->Lt1);         // Flowering tent - Light1
  Ls1 = new LightSensor(F("Ls1"), this, &ModuleSettings->Ls1);        // Flowering tent - Light Sensor1
  DHT1 = new DHTSensor(F("DHT1"), this, &ModuleSettings->DHT1);       // Flowering tent - Temp+Humidity Sensor1
  Lt2 = new Lights_Web(F("Lt2"), this, &ModuleSettings->Lt2);         // Vegetative tent - Light2
  Ls2 = new LightSensor(F("Ls2"), this, &ModuleSettings->Ls2);        // Vegetative tent - Light Sensor2
  DHT2 = new DHTSensor(F("DHT2"), this, &ModuleSettings->DHT2);       // Vegetative tent - Temp+Humidity Sensor2
  DHT3 = new DHTSensor(F("DHT3"), this, &ModuleSettings->DHT3);       // External Temp+Humidity Sensor3
  // Pow1 = new PowerSensor(F("Pow1"), this, &Serial2); // For PZEM004T V1.0 or PZEM004T V2.0
  Pow1 = new PowerSensorV3(F("Pow1"), this, &Serial2);                                         // Only for PZEM004T V3.0)
  HempyModule1 = new HempyModule_Web(F("Hemp1"), this, &ModuleSettings->HempyModule1);         // Relays ESPHome/Home Assistant commands to the Hempy module and receives sensor readings
  AeroModule1 = new AeroModule_Web(F("Aero1"), this, &ModuleSettings->AeroModule1);            // Relays ESPHome/Home Assistant commands to the Aeroponics module and receives sensor readings
  ReservoirModule1 = new ReservoirModule_Web(F("Res1"), this, &ModuleSettings->ReservoirMod1); // Relays ESPHome/Home Assistant commands to the Reservoir module and receives sensor readings
  addToReportQueue(this);                                                                      //< Attach to the report event: When triggered the module reports to the serial output
  addToRefreshQueue_FiveSec(this);                                                             //< Attach to a trigger that fires every five seconds and calls refresh_FiveSec()
  addToCommandQueue(this);
}

void MainModule::runAll()
{
  run1min();
  run1sec();
  run5sec();
}

void MainModule::report()
{
  time_t Now = now(); // One snapshot for all fields
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"M\":\"%d\",\"D\":\"%d\",\"T\":\"%04d/%02d/%02d-%02d:%02d:%02d\",\"R\":\"%d\"}}"),
             (PGM_P)Name, Metric, Debug,
             year(Now), month(Now), day(Now), hour(Now), minute(Now), second(Now), getFreeMemory());
  logToSerials(LongMessage, true, 0);
}

bool MainModule::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  if (isCmd(PSTR("D")))
  {
    setDebug(!Debug);
  }
  else if (isCmd(PSTR("U")))
  {
    setMetric(!Metric);
    runAll(); // Refresh all components and send their status to the Serial output
  }
  else if (isCmd(PSTR("R")))
  {
    runAll();
    logToSerials(getName(F("reporting")), true, 1);
  }
  else if (isCmd(PSTR("RD")))
  {
    restoreDefaults(); // Writes the sketch defaults to the EEPROM and restarts, does not return
  }
  else
  {
    return false;
  }
  return true;
}

bool MainModule::getDayMode()
{
  return Lt1->getStatus() || Lt2->getStatus() || !Ls1->getDark() || !Ls2->getDark(); // True if any light is on OR either light sensor detects light
}

char *MainModule::getDayModeText()
{
  return toText(getDayMode());
}

bool MainModule::waitForAckPayload(uint8_t TimeoutMs)
{
  unsigned long Started = millis();
  do
  {
    if (Wireless->isAckPayloadAvailable())
      return true;
  } while (millis() - Started < TimeoutMs);
  return false;
}