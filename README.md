> **Warning: breaking change, ESP-link replaced by Home Assistant (ESPHome).**
> The Main module no longer uses an ESP8266 running ESP-link firmware as a serial to Wi-Fi bridge. The ESP8266 now runs [ESPHome](https://esphome.io/) and connects the Main module to [Home Assistant](https://www.home-assistant.io/), which provides the sensors, controls, graphs and the dashboard.
>
> What changed if you built the old version:
> * **ESP8266:** flash `ESPHome_MainESP.yaml` with ESPHome instead of ESP-link.
> * **Main module sketch:** upload `Gbox420_Mega_Main_ESPHome.ino`. The old `Gbox420_Mega_Main` sketch is no longer maintained, it is only available in the git history.
> * **Serial link:** the Main module now prints one JSON line per component and accepts `CMD:` and `TIME:` lines (see [Serial link](#serial-link-main-module---espho-me)).
> * **Home Assistant is now required** for remote monitoring and control, follow the [Getting started](#getting-started) steps.
> * The wireless modules (Aero, Hempy, Reservoir) keep working on their own.

# Gbox420

## DEV branch: dual-tent hardware layout

> **Work in progress:** This branch adds separate **Flowering** and **Vegetative** tent support, including **two new DHT sensors** (`DHT2`, `DHT3`) and **one new light sensor** (`Ls2`). It will be merged into `master` once the dual-tent concept is fully ready.

### What a Tent contains

A **Tent** is a logical Home Assistant grouping for one growing space. Each tent has four Main module components:

| Tent component | Flowering tent | Vegetative tent | What it does |
|---|---|---|---|
| DHT sensor | `DHT1` | `DHT2` | Measures air temperature and humidity |
| Light sensor (`LightSensor`) | `Ls1` | `Ls2` | Measures analog light level and detects dark/light |
| Internal fan | `Fan1` | `Fan2` | Provides single-speed air circulation |
| PWM-dimmable light | `Lt1` | `Lt2` | Controls the LED relay, PWM brightness, timer and temporary dimming |

`DHT3` is an additional external temperature/humidity sensor, and `FanE` is the shared two-speed exhaust fan; neither belongs to an individual tent. The firmware continues to report each component separately, so Home Assistant can group them into a tent without changing the JSON format.

![Main module hardware for the dual-tent layout](site/images/arduino/main-module/01-main-module-37816e4d.png)

*Main module hardware updated for the Flowering and Vegetative tent layout.*

![8-channel relay module for the dual-tent layout](site/images/arduino/main-module/21-relay-module-af489173.png)

*Relay hardware updated for two single-speed internal fans: `Fan1` (Flowering) and `Fan2` (Vegetative).*

**An Arduino based grow box controller: LED lighting, ventilation, hydroponic and aeroponic watering, wireless sensor modules and a Home Assistant dashboard.**

[Assembly guide](https://growboxguy.github.io/Gbox420/) |
[Code documentation](https://growboxguy.github.io/Gbox420/docs/) |
[Patreon](https://www.patreon.com/growboxguy)

## What is Gbox420?

Gbox420 is a build guide and firmware for indoor gardeners who want an automated grow box. It combines PWM dimmed LED lights, two single-speed internal fans, a two-speed exhaust fan with a carbon filter, and power monitoring. It is controlled and monitored from Home Assistant.

For the growing medium there are two options: coco soil based **Hempy buckets** or a soilless **Aeroponics tote** (with a pressure tank). A **Reservoir module** keeps an eye on the nutrient solution.

The information presented here was gathered from forums, articles and videos, combined with personal experience and feedback from the growing community. Hope to hear from you too!

## Highlights

* **Lights**: relay switching, PWM dimming, an on/off timer (also works over midnight) and a temporary dimming mode for working on the plants
* **Ventilation**: two single-speed internal fans (flowering and vegetative tents) and a two-speed exhaust fan
* **Wireless modules**: Hempy, Aeroponics and Reservoir modules run on their own and report to the Main module over an nRF24L01+ radio link
* **Sensors**: temperature and humidity (DHT11 / DHT22), light (LM393), AC power, energy, voltage and current (PZEM004T V3.0), reservoir pH, TDS, weight and temperatures
* **Home Assistant**: an ESP8266 running ESPHome relays the Main module to Home Assistant, which provides sensors, controls, graphs and a ready made dashboard
* **Safe by design**: watchdog on every module, pump timeouts, request flags that are only cleared when a module confirms them, and commands that are dropped for offline modules
* **Metric and imperial units**: switchable at runtime
* **Documented code**: the complete source is documented with Doxygen and published automatically

## Architecture

```
 Home Assistant  <--- Wi-Fi --->  ESP8266 (ESPHome)  <--- serial, 115200 baud --->  Main module (Mega 2560)
                                                                                         |
                                                                                   nRF24L01+ radio
                                                                          ______________|______________
                                                                         |              |              |
                                                                   Hempy module   Aero module   Reservoir module
                                                                     (Nano RF)     (Nano RF)       (Nano RF)
```

* The **Main module** switches the lights and fans, reads the grow box sensors, polls the three wireless modules and prints one JSON line per component to its serial port.
* The **ESP8266** forwards those lines to Home Assistant as events and sends Home Assistant commands back to the Main module.
* The **Nano modules** control their own hardware (pumps, solenoids, scales) and keep working if the radio link is lost.

## The modules

The complete kit includes the Main, Aeroponics, Hempy bucket and Reservoir modules, two LED drivers, AC outlets for two single-speed internal fans, and a dual-speed exhaust fan.

![Physical overview](https://lh3.googleusercontent.com/pw/ACtC-3eaGQD-ZrbG_jQPcvH0MqhBifQFIfGyrfq49SbDHr_pT9wdi1mHTIPFNX3RU0QFcKM0DrfoZFnSleH4EOVYjvL7UsD7UDHblcxxBvI66pMtYg7XcAaEw7cnCFCLLJ_hl-cDsuFJ-PE8V-_AuW5IAfA-=w1200-h855-no?authuser=0)

| Module | Based on | What it does | Placement |
|---|---|---|---|
| [Main module](Gbox420_Mega_Main_ESPHome/README.md) | Arduino Mega2560 + ESP8266 | Switches AC power to the two PWM dimmed LED drivers, two single-speed internal fans, a dual-speed exhaust fan and the 12V DC power brick powering all modules. Collects the readings of the other modules wirelessly and relays everything to Home Assistant | Outside the grow box |
| Main module extensions | Two UTP-cable extensions | One DHT + LightSensor per tent; DHT3 inside the Main module for external temperature/humidity | Inside the grow box and Main module |
| [Reservoir module](Gbox420_Nano_Reservoir/README.md) | Arduino Nano RF | Reservoir weight, water temperature, pH, TDS, waste reservoir weight, and the air temperature and humidity around the reservoir | At the reservoir |
| [Hempy module](Gbox420_Nano_Hempy/README.md) | Arduino Nano RF | Weighs two Hempy buckets and controls their watering | At the buckets |
| [Aeroponics module](Gbox420_Nano_Aero/README.md) | Arduino Nano RF | Measures the tank pressure and controls the high pressure pump, bypass solenoid and spray solenoid | At the aeroponics tote |

Assembly guides: [Main](https://growboxguy.github.io/Gbox420/arduino/main-module.html), [Reservoir](https://growboxguy.github.io/Gbox420/arduino/reservoir-module.html), [Hempy](https://growboxguy.github.io/Gbox420/hempy-bucket/hempy-module.html), [Aeroponics](https://growboxguy.github.io/Gbox420/aeroponics/aero-module.html).

### Main module

![Main module](https://lh3.googleusercontent.com/pw/ACtC-3f9mNWcEYjtU5f1tdHX-KMrAYjO2jOn3d1OxBzmNKc2Ks3GEG6k4sIKgxc0RuagOZo2bk1hZBxS4kohtNuJ7_UDDagushsACgsxv-13qPD7kYhtlzTT3KzXf8dS6np45RzBocGLAsESsg74DEi4yTlV=w1200-h801-no?authuser=0)
![Main module circuit](https://docs.google.com/drawings/d/e/2PACX-1vRC9YnKQyRT-BbdW2CJempLox1jY8OYQcGt8fqEfR0KcsUc03bmKwdV0i7CHmldAey-ZC_nQ66AJLzg/pub?w=1221&h=896)

### Main module extensions

Two UTP-cable-connected extensions are used, one for each tent. Each extension contains one DHT temperature/humidity sensor and one LightSensor:

- **Flowering tent extension:** `DHT1` + `Ls1`
- **Vegetative tent extension:** `DHT2` + `Ls2`

A separate `DHT3` sensor is located inside the Main module to measure external temperature and humidity. It is not part of either UTP extension.

![Main module sensor extensions](https://lh3.googleusercontent.com/pw/ACtC-3d0RY9H_sS4tyf9QsXPbRu4Dmo3j0MkfTi_iXFxKPSlXgyHFsKGfHFe1g0NQ0Vhz4qsiYNV4oVIYgt9rUr-bMQV9dXvcj3nk_4XGrgWVfTf-nATa9yZM1hk4IYu6m5Ze6bTE3ZDnEiA_IBzIqji3BDl=w1200-h801-no?authuser=0)

| Sensor | Location | Pin(s) |
|---|---|---|
| `DHT1` | Flowering tent UTP extension | DAT 3 |
| `DHT2` | Vegetative tent UTP extension | DAT 4 |
| `DHT3` | Inside the Main module (external) | DAT 5 |
| `Ls1` (LightSensor1) | Flowering tent UTP extension | D0 6, analog A0 |
| `Ls2` (LightSensor2) | Vegetative tent UTP extension | D0 7, analog A1 |

> **LightSensor1 D0 was moved from port 4 to 6 (Arduino digital pin 6).** Port 4 is now assigned to DHT2.

### Reservoir module

![Reservoir module](https://lh3.googleusercontent.com/pw/ACtC-3f2VaMcisIGxvBNdvfefVLztVS8ZZoiRN75YegEpFTWzUvLPIjvvQJEbDnwNDv7SrEL5GUPgjhy8asU0VALJWJWtYywP_0PrXSf4Sbr8mNe1UWMq12Ejylk7H2nVonGVy5qJL29gRUssHa5AtaVk5Xe=w1200-h801-no?authuser=0)
![Reservoir module circuit](https://docs.google.com/drawings/d/e/2PACX-1vSfzr-Qo707T3XRYzlI7oIvKwaRDy8id4djM5NCXVZ2nAKsX4DpJgrSdjnDUEpDk1D_JwWLpNoyjh_m/pub?w=1134&h=1025)

### Hempy module

The module controls two Hempy buckets: it weighs each bucket and waters it when the bucket dries out.

![Hempy module](https://lh3.googleusercontent.com/pw/ACtC-3dudHmGC8n4Kcgwcb-83gjC90rDndVKHWDJVZBVMnE6PNbyAThh4SHS5ZNTrKT6reoeZtoBUqaVVOZ6g1n4gIZ5182V9bFkOo8Whkh0aAA8t2sMvJTbO-WKcAyJIwn-IEUC7KWZ5bfSq27Xfs6glVSD=w1200-h801-no?authuser=0)
![Hempy module circuit](https://docs.google.com/drawings/d/e/2PACX-1vTWVrmTSdWCOkS6FvIopGMlXBbXineVb2dVuMd0gzMYfiOSRRxonShToh1yVhzlUk7z0l_m_4dmdzXK/pub?w=1402&h=1280)

### Aeroponics module

Sprays the roots on a timer and keeps the pressure tank between a minimum and maximum pressure: the pump refills the tank, a bypass solenoid releases the pressure after every spray.

![Aeroponics module](https://lh3.googleusercontent.com/pw/ACtC-3eiagyhv_J80jMzoPd-cynOjpfpJTxiGapRe3wNWmgyJnsxzGZbGnULGq9hxq6lds4vKPzBIYIhXW7J4ivQXb3hWxPlNT90PDObBekW19Pd2uMQFC2vSQevob1vP_xZd7tKOi5Ae9vfTJLv8udcrCRk=w1200-h801-no?authuser=0)
![Aeroponics module circuit](https://docs.google.com/drawings/d/e/2PACX-1vR9k1PyaGxHF96g6h5N584SenhRAB8ujhQGUOG13SG0zChlUi3Za6yuk8ebTwrvOvEnb6CUAJRhlvD3/pub?w=1082&h=1062)

## Getting started

1. **ESP8266:** flash `ESPHome_MainESP.yaml` with ESPHome. Create the secrets `mainesp_encryption_key`, `mainesp_wifi_ssid` and `mainesp_wifi_password`.
2. **Main module:** upload `Gbox420_Mega_Main_ESPHome.ino` to the Mega 2560. Disconnect the ESP8266 from the Mega's RX0/TX0 pins during the upload (Serial0 is shared with USB).
3. **Wireless modules:** upload the Aero, Hempy and Reservoir sketches to the Nanos. The wireless address of each module must match the name used by the Main module (`Aero1`, `Hemp1`, `Res1`).
4. **Home Assistant:** copy `configuration_gbox420_main.yaml` next to `configuration.yaml` and add this package entry to `configuration.yaml`:

   ```yaml
   homeassistant:
     packages:
       gbox420: !include configuration_gbox420_main.yaml
   ```

   Import `HomeAssistant_Dashboard.yaml` as a dashboard. The dashboard uses the HACS cards multiple-entity-row, fold-entity-row, numberbox-card, stack-in-card, decluttering-card, mini-graph-card and card-mod. Its optional extra tabs show Node-RED, Grafana and Google Sheets pages.
5. Check the pins and defaults in each sketch's `Settings.h`, calibrate the scales and the pH sensor, and open the dashboard.

> **Safety:** the lights, fans and air pump switch mains voltage, and the aeroponics pump holds pressure. Build and wire the AC side only if you are qualified to, and test the pump timeouts before leaving the system unattended. Plants in an aeroponics tote dry out within hours if spraying stops.

## How it works

### Scheduling and reports

Components subscribe to queues in their constructor and the module calls them on a timer:

| Queue | Called | Used for |
|---|---|---|
| Refresh, 1 second | every second | Timers, dimming timeout, queued sounds, pump and state machine timers, wireless sync requests |
| Refresh, 5 seconds | every 5 seconds | Sensor readings, wireless message exchange |
| Refresh, 1 minute | every minute | Re-applying relay states, TDS reading |
| Report | every 5 seconds | A short JSON report of each component to the serial output |

Reports are compact JSON, one line per component, for example `{"Lt1":{"S":"1","B":"80", ...}}`. The Aeroponics module also runs a 100 ms thread for the precise timing of the spray.

### Serial link (Main module <-> ESPHome)

One message per line at 115200 baud:

| Direction | Line | Meaning |
|---|---|---|
| Main -> ESPHome | `{...}` | JSON report, fired in Home Assistant as the event `esphome.gbox_main_json` |
| Main -> ESPHome | other text | Log message, event `esphome.gbox_main_message` |
| ESPHome -> Main | `CMD:<command>:<value>` | Runs a command, for example `CMD:Lt1_B:75` |
| ESPHome -> Main | `TIME:yyyy:mm:dd:hh:mm:ss` | Sets the clock |

From Home Assistant call the action `esphome.mainesp_send_command` with the fields `command` and `data`.

### Wireless link

The Main module talks to the Hempy, Aeroponics and Reservoir modules with nRF24L01+ radios:

* The Main module is always the transmitter. The module answers in the pre-cached acknowledgement (ACK) payload.
* A message is at most 32 bytes. The message structs are shared between the Main module and the modules in the `WirelessCommands_*.h` headers, so both sides always agree on the layout.
* An exchange starts with a Reset message, followed by a module command and the command packages. It stops early when a message is not acknowledged and is retried at the next refresh.
* Request flags (start watering, tare, spray now...) stay set until the module confirms them in its response.
* Commands are dropped while a module is offline, so they never fire hours later when it comes back.
* A command triggers an exchange within a second, otherwise the modules are polled every 5 seconds. A module is shown as offline after about a minute without a response.
* The wireless address of each module is its name (`Hemp1`, `Aero1`, `Res1`).

### Settings

Every module keeps its settings in the EEPROM. The defaults are in the `Settings.h` of each sketch. Changing a default in the file does **not** change the stored value: increase `Version` after changing the settings struct, or send the `Main1_RD` command to restore the Main module defaults.

| Module | `Version` |
|---|---|
| Main | 5 |
| Aeroponics | 10 |
| Hempy | 20 |
| Reservoir | 14 |

The Main module also stores the setpoints of the wireless modules and pushes them at every exchange, so the Main values win once a module is online.

**Units:** the `Main1_U` command switches between metric and imperial. Readings change units right away, but **stored setpoints are not converted** (a 7 bar maximum pressure becomes 7 psi). Re-enter the setpoints after switching.

### Remote commands

Components that can be controlled remotely handle commands named `Name_Command`, with an optional value. For example `Lt1_B` with the value `50` sets the brightness of the first light to 50%. Boolean values accept `1`, `on`, `true` or `yes`. An unknown command is always logged as `Unknown command`.

<details>
<summary>Command reference</summary>

| Target | Commands |
|---|---|
| Main module (`Main1`) | `D` toggle debug, `U` toggle metric / imperial units, `R` report everything now, `RD` restore the default settings and restart |
| `Lights` (`Lt1`, `Lt2`) | `On`, `Of`, `S` (0/1), `TOn`, `TOf`, `T` (0/1), `OnH`, `OnM`, `OnT` (hhmm), `OfH`, `OfM`, `OfT` (hhmm), `D` toggle temporary dimming, `B` (0-100), `DD` (1-255 minutes) |
| `Fan` (`Fan1`, `Fan2`, `FanE`) | `O` off, `L` on/low, `H` high (two-speed only; single-speed fans turn on for either `L` or `H`) |
| `AirPump` (`Ap1`) | `On`, `Of`, `S` (0/1) |
| `Sound` (`Sound1`) | `E` (0/1, no value toggles) |
| Reservoir module (`Res1`) | `T` tare the reservoir scale, `TW` tare the waste reservoir scale |
| Aeroponics module (`Aero1`) | `SprayEn`, `SprayDis`, `SprayNow`, `SprayOff`, `PumpOn`, `PumpOff`, `PumpDis`, `Mix`, `T` tare, `Refill`, `Drain`; settings: `Dur`, `PMn`, `PMx`, `DI`, `NI`, `PS`, `PT`, `PP` |
| Hempy module (`Hemp1`) | Per bucket (`B1...` or `B2...`): `On`, `Off`, `Dis`, `TareB`, `TareDW`; settings: `WI`, `SW`, `MW`, `DT`, `ET`, `PS`, `T`, `D`. Example: `Hemp1_B1On` |

</details>

## Components

Every part of the grow box is a C++ class.

| Where | Component | Hardware |
|---|---|---|
| Main | `Lights` | AC relay (active LOW) and a PWM output driving a dimming optocoupler. Brightness 0-100%, ON/OFF timer, temporary dimming for 1-255 minutes |
| Main | `Fan` | `Fan1`/`Fan2` use one on/off relay; `FanE` uses power and speed relays. Speed 0 (off), 1 (on/low), 2 (high, two-speed only) |
| Main | `AirPump` | Relay (active LOW) |
| Main | `DHTSensor` | DHT11 / DHT22, read every 5 seconds; instances `DHT1`, `DHT2`, and `DHT3` |
| Main | `LightSensor` | LM393 module: analog light level (0-1023) and a digital dark / light output; instances `Ls1` and `Ls2` |
| Main | `PowerSensorV3` | PZEM004T V3.0 on a hardware serial port: power, energy, voltage, current, frequency, power factor |
| Main | `Sound` | Piezo buzzer: queued on / off beeps as feedback, plus an easter egg melody |
| Hempy | `HempyBucket` | Watering state machine of one bucket (weight based) |
| Hempy, Aero, Reservoir | `WeightSensor` | HX711 load cell amplifier, with remote tare |
| Hempy | `WaterPump` | PWM pump with a safety timeout |
| Aeroponics | `Aeroponics` | Spray, refill, drain and mix state machine of the pressure tank |
| Aeroponics | `PressurePump` | PWM high pressure pump with a bypass solenoid |
| Aeroponics | `PressureSensor` | Analog pressure sensor with a moving average |
| Reservoir | `PHSensor`, `TDSSensor` | Analog pH and TDS sensors (TDS is temperature compensated) |
| Reservoir | `WaterTempSensor` | DS18B20 waterproof temperature sensor |
| All wireless modules | `DHTSensor` (Reservoir only), `Sound` | Air temperature and humidity, buzzer |

## Source code

Everything derives from one small base class:

```
Common                       name, report(), refresh_Sec/FiveSec/Minute()
 |- Module                   queues of components, runs their report and refresh functions
 |   |- Module_Web           adds the command queue for remote commands
 |   |   '- MainModule       owns every component and the wireless transmitter
 |   '- HempyModule, AeroModule, ReservoirModule    the wireless modules (run on the Nanos)
 |- Common_Web               interface: commandEvent() handles a remote command
 |   |- AeroModule_Web, HempyModule_Web, ReservoirModule_Web    wireless module proxies (Main side)
 |   '- Lights_Web, Fan_Web, AirPump_Web, Sound_Web             Main components with remote commands
 '- Lights, Fan, AirPump, DHTSensor, LightSensor, PowerSensorV3, Sound,
    WeightSensor, WaterPump, HempyBucket, PressureSensor, PressurePump, Aeroponics,
    PHSensor, TDSSensor, WaterTempSensor          the components
```

Shared helpers (number to text conversions, unit conversions, parsing) are in `Helpers.h` / `Helpers.cpp`. The wireless message layouts are in `WirelessCommands_Aero.h`, `WirelessCommands_Hempy.h` and `WirelessCommands_Reservoir.h`, included by both sides of the link.

### Repository layout

```
Gbox420_Mega_Main_ESPHome/     Main module sketch, ESPHome and Home Assistant files
Gbox420_Nano_Aero/             Aeroponics module sketch
Gbox420_Nano_Hempy/            Hempy module sketch
Gbox420_Nano_Reservoir/        Reservoir module sketch
src/Components/                Component classes
src/Components_Web/            Web components with remote commands
src/Modules/                   Module classes
src/Modules_Web/               Web modules with remote commands
Test_Sketches/                 Calibration sketches (weight sensors..)
```

Each sketch folder has a `Settings.h` (pins and defaults), a `sketch.yaml` (board and optional pinned libraries) and a `src` folder with the classes above.

### Libraries

| Module | Libraries |
|---|---|
| Main | RF24, ArduinoThread, Time, DHT sensor library, Adafruit Unified Sensor, Bonezegei_PZEM004T |
| Aeroponics | RF24, ArduinoThread, Time, HX711, movingAvg |
| Hempy | RF24, ArduinoThread, Time, HX711 |
| Reservoir | RF24, ArduinoThread, Time, HX711, DHT sensor library, Adafruit Unified Sensor, OneWire, DallasTemperature |

### Build and upload

The default build scripts install the latest library versions and compile with each sketch's board FQBN. On Windows they use the bundled `libraries/arduino-cli.exe`, so a separate Arduino CLI installation is not required; otherwise they fall back to `arduino-cli` on `PATH`. The scripts automatically install the `arduino:avr` core if it is missing; `-SkipLibraryUpdate` only skips library updates, not core installation.

Build all sketches:

```powershell
.\build.ps1
```

Or on Linux/macOS:

```bash
./build.sh
```

Normal builds save firmware under `build/<project>/`.

#### Parameters

| Parameter | PowerShell (`build.ps1`) | Bash (`build.sh`) | Description |
|---|---|---|---|
| Sketch selection | `-Sketch <name>` | `<name> ...` | Build only the selected sketch(es); the default is all four. |
| Skip library updates | `-SkipLibraryUpdate` | `SKIP_LIBRARY_UPDATE=1` | Reuse installed libraries. The `arduino:avr` core is still installed if missing. |
| Verify only | `-VerifyOnly` | `-VerifyOnly` or `--verify-only` | Compile without saving firmware output. Cannot be combined with `-Upload`. |
| Upload | `-Upload` | `-Upload` | Build all selected sketches first, then select a port interactively for each upload. |

For example:

```powershell
.\build.ps1 -Sketch Gbox420_Nano_Aero
.\build.ps1 -Sketch Gbox420_Nano_Aero -Upload
```

```bash
./build.sh Gbox420_Nano_Aero
./build.sh Gbox420_Nano_Aero -Upload
```

During upload, the menu includes `C) Cancel all uploads`, which stops the remaining uploads. The `sketch.yaml` profiles remain available for reproducible builds with their pinned versions.

## Code documentation

The code documentation is generated with [Doxygen](https://www.doxygen.nl/) by a GitHub Action (`.github/workflows/Doxygen.yml`) on every push to the `master` branch:

* The Pages workflow publishes the generated documentation to [`/docs/`](https://growboxguy.github.io/Gbox420/docs/).
* The Doxygen warnings log is attached to every run as the `doxygen-warnings` artifact

To build it locally install Doxygen and Graphviz, then run this in the repository root:

```
doxygen Doxyfile
```

The result is in the `html` folder. This README is the main page.

### Documenting new code

* Start every file with a `\file` block (`\brief`, `\author`)
* Document classes and functions in the header, with `\brief`, `\param` and `\return` where they matter
* Use `///<` after a member to document it in one line
* Every text conversion function returns a shared buffer: say so in its documentation, with `\attention` where it can bite

## Support and community

Questions, ideas and build photos are welcome:

* [Assembly guide](https://growboxguy.github.io/Gbox420/)
* [GitHub](https://github.com/growboxguy/Gbox420)
* [Facebook](https://www.facebook.com/Gbox420-1495966037151416/)
* [Tumblr](https://www.tumblr.com/blog/growboxguy)
* [Twitter](https://twitter.com/growboxguy)
* [Patreon](https://www.patreon.com/growboxguy)
* [GrowBoxGuy@gmail.com](mailto:GrowBoxGuy@gmail.com)

Project made by [GrowBoxGuy](https://growboxguy.github.io/Gbox420/).
