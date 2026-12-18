#include "MainModule_Web.h"
#include "HempyModule_Web.h"
#include "AeroModule_Web.h"
#include "ReservoirModule_Web.h"
#include "../Components_Web/Sound_Web.h"
#include "../Components/DHTSensor.h"
#include "../Components_Web/Lights_Web.h"
#include "../Components_Web/LightSensor_Web.h"
#include "../Components_Web/Fan_Web.h"
// #include "../Components_Web/Fan_PWM_Web.h"
#include "../Components_Web/AirPump_Web.h"
// #include "../Components/PowerSensor.h"  ///< For PZEM004T V1.0 or PZEM004T V2.0
#include "../Components/PowerSensorV3.h" ///< Only for PZEM004T V3.0
 
/**
 * @brief Constructor: creates an instance of the class, loads the EEPROM stored persistent settings, creates components that the instance controls, and subscribes to events
 */
MainModule::MainModule(const __FlashStringHelper *Name, Settings::MainModuleSettings *DefaultSettings, RF24 *Wireless)
    : Common(Name), Common_Web(Name), Module(Name), Module_Web(Name)
{
  SerialReportDate = &DefaultSettings->SerialReportDate;
  SerialReportMemory = &DefaultSettings->SerialReportMemory;
 
  this->Wireless = Wireless;
  Sound1 = new Sound_Web(F("Sound1"), this, &ModuleSettings->Sound1); ///< Passing ModuleSettings members as references: Changes get written back to ModuleSettings and saved to EEPROM. The Sound constructor also sets SoundFeedback, used by the child objects
  FanI = new Fan_Web(F("FanI"), this, &ModuleSettings->FanI);         ///< Internal fan. passing parameters: 1. Component name; 2. MainModule object the component belongs to; 3. Persistent settings stored in EEPROM)
  FanE = new Fan_Web(F("FanE"), this, &ModuleSettings->FanE);         ///< Exhaust fan.
  // FanI = new Fan_PWM(F("FanI"), this, &ModuleSettings->FanI);
  // FanE = new Fan_PWM(F("FanE"), this, &ModuleSettings->FanE);
  Ap1 = new AirPump_Web(F("Ap1"), this, &ModuleSettings->Ap1);          ///< Air pump
  Lt1 = new Lights_Web(F("Lt1"), this, &ModuleSettings->Lt1);           ///< Light1
  Lt2 = new Lights_Web(F("Lt2"), this, &ModuleSettings->Lt2);           ///< Light2 (optional)
  Ls1 = new LightSensor_Web(F("Ls1"), this, &ModuleSettings->Ls1, Lt1); ///< Passing an extra Light object as parameter: Calibrates the light sensor against the passed Light object
  DHT1 = new DHTSensor(F("DHT1"), this, &ModuleSettings->DHT1);
  // Pow1 = new PowerSensor(F("Pow1"), this, &Serial2); ///< For PZEM004T V1.0 or PZEM004T V2.0
  Pow1 = new PowerSensorV3(F("Pow1"), this, &Serial2);                                         ///< Only for PZEM004T V3.0)
  HempyModule1 = new HempyModule_Web(F("Hemp1"), this, &ModuleSettings->HempyModule1);         ///< Module used to relay Settings/MQTT/Website commands to the Hempy module and receive sensor readings
  AeroModule1 = new AeroModule_Web(F("Aero1"), this, &ModuleSettings->AeroModule1);            ///< Module used to relay Settings/MQTT/Website commands to the Aeroponics module and receive sensor readings
  ReservoirModule1 = new ReservoirModule_Web(F("Res1"), this, &ModuleSettings->ReservoirMod1); ///< Module used to relay Settings/MQTT/Website commands to the Reservoir module and receive sensor readings
  // ACMotorModule1 = new ACMotorModule_Web(F("Moto1"), this, &ModuleSettings->ACMotor1);          ///< Module used to relay Settings/MQTT/Website commands to the Reservoir module and receive sensor readings
  addToReportQueue(this);          //< Attach to the report event: When triggered the module reports to the Serial Console or to MQTT
  addToRefreshQueue_FiveSec(this); //< Attach to a trigger that fires every five seconds and calls refresh_FiveSec()
  addToCommandQueue(this);
}
 
/**
 * @brief Runs all the refresh functions
 *  */
void MainModule::runAll()
{
  run1min();
  run1sec();
  run5sec();
}
 
/**
 * @brief Report current state in a JSON format to the LongMessage buffer
 */
void MainModule::report()
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"M\":\"%d\",\"D\":\"%d\",\"T\":\"%04d/%02d/%02d-%02d:%02d:%02d\",\"R\":\"%d\"}}"),
             (PGM_P)Name, Metric, Debug,
             year(), month(), day(), hour(), minute(), second(), getFreeMemory());
  logToSerials(LongMessage, true, 0);
}
 
/**
 * @brief Process commands received from MQTT subscription or from the ESP-link website
 */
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
    runAll(); ///< Refresh all components and send their status to the Serial output
  }
  else if (isCmd(PSTR("R")))
  {
    runAll();
    logToSerials(getName(F("reporting")), true, 1);
  }
  else
  {
    return false;
  }
  return true;
}
 
bool MainModule::getDayMode()
{
  return Lt1->getStatus() || Lt2->getStatus() || !Ls1->getDark(); ///< True if any of the lights are on OR the light sensor is detecting light
}
 
char *MainModule::getDayModeText()
{
  return toText(getDayMode());
}
 
/**
 * @brief Waits for the acknowledgement payload of the last wireless write()
 * @details Replaces a fixed 50 ms delay: usually returns within a millisecond, waits 50 ms at most
 */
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
 