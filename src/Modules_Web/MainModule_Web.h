/*! \file
 *  \brief     Complete Main module with all of its components
 *  \details   Responsible for setting up each module, updating their statuses and reporting it
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 */

#pragma once

#include "420Module_Web.h"
#include "RF24.h"

// forward declaration of classes
class Sound_Web;
class Lights_Web;
class Fan_Web;
class AirPump_Web;
// class PowerSensor;  // For PZEM004T V1.0 or PZEM004T V2.0
class PowerSensorV3; // Only for PZEM004T V3.0
class DHTSensor;
class LightSensor;
class HempyModule_Web;
class AeroModule_Web;
class ReservoirModule_Web;

/**
  \brief Complete MainModule with all of its components
  \details Responsible for setting up each module, updating their statuses and reporting it.
  Commands: D (toggle Debug), U (toggle Metric units), R (report everything now), RD (restore the default settings and restart)
*/
class MainModule : virtual public Common_Web, virtual public Module_Web
{
public:
  /** \brief Constructor: creates the components, loads the stored settings and subscribes to the report, refresh and command queues
   *  \param Name            Name of the instance, stored in flash: F("..")
   *  \param DefaultSettings Stored settings of the Main module
   *  \param Wireless        Pointer to the NRF24L01 wireless transmitter */
  MainModule(const __FlashStringHelper *Name, Settings::MainModuleSettings *DefaultSettings, RF24 *Wireless);

  RF24 *Wireless = nullptr;    ///< Pointer to NRF24L01 wireless transmitter
  Sound_Web *Sound1 = nullptr; ///< Pointer to a Piezo speaker - sound feedback
  Fan_Web *Fan1 = nullptr;     ///< Flowering tent - single-speed internal fan
  Fan_Web *Fan2 = nullptr;     ///< Vegetative tent - single-speed internal fan
  Fan_Web *FanE = nullptr;     ///< Exhaust fan (shared by both tents, two-speed)
  AirPump_Web *Ap1 = nullptr;  ///< Air pump
  Lights_Web *Lt1 = nullptr;   ///< Pointer to the flowering tent light assembly (Light 1)
  Lights_Web *Lt2 = nullptr;   ///< Pointer to the vegetative tent light assembly (Light 2)
  LightSensor *Ls1 = nullptr;  ///< Pointer to the flowering tent light sensor (Ls1)
  LightSensor *Ls2 = nullptr;  ///< Pointer to the vegetative tent light sensor (Ls2)
  // PowerSensor_Web *Pow1 = nullptr;              // For PZEM004T V1.0 or PZEM004T V2.0
  PowerSensorV3 *Pow1 = nullptr;                   ///< Only for PZEM004T V3.0
  DHTSensor *DHT1 = nullptr;                       ///< Pointer to the flowering tent temperature/humidity sensor (DHT1)
  DHTSensor *DHT2 = nullptr;                       ///< Pointer to the vegetative tent temperature/humidity sensor (DHT2)
  DHTSensor *DHT3 = nullptr;                       ///< Pointer to the external temperature/humidity sensor (DHT3)
  AeroModule_Web *AeroModule1 = nullptr;           ///< ESPHome/Home Assistant command interface for an AeroModule
  ReservoirModule_Web *ReservoirModule1 = nullptr; ///< ESPHome/Home Assistant command interface for a ReservoirModule
  HempyModule_Web *HempyModule1 = nullptr;         ///< ESPHome/Home Assistant command interface for a HempyModule

  /** \brief Processes a command received from ESPHome or Home Assistant
   *  \param Command Command text in the form Name_Command
   *  \param Data    Value sent with the command, not used
   *  \return true if the command was handled, false otherwise */
  bool commandEvent(char *Command, char *Data) override;

  /** \brief Reports the current state in JSON format to the serial output
   *  \details Reported fields: Metric, Debug, current date and time, free memory */
  void report() override;

  /** \brief Checks whether it is daytime
   *  \return true if a light is on or the light sensor detects daylight, false otherwise */
  bool getDayMode();

  /** \brief Gets the day mode as text
   *  \return "1" or "0", stored in ShortMessage */
  char *getDayModeText();

  void runAll(); ///< Refreshes all components and sends their status to the Serial output

  /** \brief Waits for the acknowledgement payload of the last wireless write()
   *  \details Replaces a fixed 50 ms delay: usually returns within a millisecond
   *  \param TimeoutMs Longest time to wait in milliseconds (default: 50)
   *  \return true if the ack payload can be read, false on timeout */
  bool waitForAckPayload(uint8_t TimeoutMs = 50);
};