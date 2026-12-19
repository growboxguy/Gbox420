<div align="center">

<img src="https://raw.githubusercontent.com/growboxguy/Gbox420/master/Gbox420.png" alt="Gbox420 logo" width="140">

# Gbox420

**An Arduino based grow box controller: LED lighting, ventilation, hydroponic and aeroponic watering, wireless sensor modules and a web interface.**

[![Doxygen](https://github.com/growboxguy/Gbox420/actions/workflows/doxygen.yml/badge.svg)](https://github.com/growboxguy/Gbox420/actions/workflows/doxygen.yml)

[Assembly guide](https://sites.google.com/site/growboxguy/) |
[Code documentation](https://growboxguy.github.io/Gbox420/) |
[DEV branch docs](https://growboxguy.github.io/Gbox420/DEV/) |
[Patreon](https://www.patreon.com/growboxguy)

</div>

## What is Gbox420?

Gbox420 is a build guide and firmware for indoor gardeners who want an automated grow box. It combines PWM dimmed LED lights, dual speed ventilation with a carbon filter, power monitoring, logging to Google Sheets and email alerting.

For the growing medium there are two options: coco soil based **Hempy buckets** or a soilless **Aeroponics tote**. A **Reservoir module** keeps an eye on the nutrient solution.

The information presented here was gathered from forums, articles and videos, combined with personal experience and feedback from the growing community. Hope to hear from you too!

![Logical overview](https://docs.google.com/drawings/d/e/2PACX-1vQsxO7OZ90bM3eCMFq2eOzFzVyCqzIKtckicU_njHFmHmpo_ga3UDpZ9YaGFs83qkIe2RCCsTgEfDv6/pub?w=1018&h=865)

## Highlights

* **Lights**: relay switching, PWM dimming, an on/off timer (also works over midnight) and a temporary dimming mode for working on the plants
* **Ventilation**: internal and exhaust fans, each with off / low / high speed
* **Wireless modules**: Hempy, Aeroponics and Reservoir modules report to the Main module over an nRF24L01+ radio link
* **Sensors**: temperature and humidity (DHT11 / DHT22), light (LM393), AC power, energy, voltage and current (PZEM004T V3.0), reservoir pH, TDS, weight and temperatures
* **Control interface**: a web interface for phones, tablets and PCs, with the Arduino serial output relayed to it
* **Logging and alerts**: Google Sheets logging and email alerts with charts attached
* **Metric and imperial units**: switchable at runtime
* **Documented code**: the complete source is documented with Doxygen and published automatically

## Screenshots

**Control interface**: the Main module hosts the control interface for the grow box. It is available on the local WiFi from a mobile, tablet or desktop PC.

![Gbox420 user interface](https://lh3.googleusercontent.com/pw/ACtC-3c-2j05-O9FE06BzfPP4TTC43UszOYteR3BX9x--eIgj4tKfLv5644zgGQKqnPrwW5-We4JG8LeEcxlS0f5Qtcsk1gxCsro-M2Rjb2eQisdS9UC6X39Kk1rIY10MSCHQdlWemWFNJNV7nkhgG0ROlZD=w898-h1092-no?authuser=0)

**Serial output on the web interface**: there is no need to connect a USB cable to monitor the Arduino's serial output, it is relayed to the grow box control website.

![Gbox420 - Web interface](https://lh3.googleusercontent.com/pw/ACtC-3dYHgQPSjFgytEfSkKt7SaMcD6PDtLsX1UcmKIsaYqmRTEyt_ZOahGe9ConQdW6uZ8q9GsIHTxhk76tvRcf5KmEgwWlppEihKlWP8yPwhm2WBIhajls76n8Gb3FLSu_x1BF6vPWWBwSeE_V--VujShi=w657-h1140-no?authuser=0)

**Email alert**: when a new alert triggers, or an existing alert is resolved, a summary email is sent. Several charts are attached to the email for a quick overview.

![Email alert example](https://lh3.googleusercontent.com/pw/ACtC-3euTh98iZcKUGZrIvDGN68GyGxAaRiwtes9e8expmese2jSrZ2UlPHhyBx_I8x5lAi4E6bpkLIdRolshcr8tI9a_B-3VDKSQUHNiFwWzL1VibNYVCNSS-1827h37dabDf49rOdkTgyjTwAYJFi7S8Go=w741-h1289-no?authuser=0)

## The modules

The complete kit includes the Main, Aeroponics, Hempy bucket and Reservoir modules, two LED drivers and AC outlets for the dual speed Internal and Exhaust fans.

![Physical overview](https://lh3.googleusercontent.com/pw/ACtC-3eaGQD-ZrbG_jQPcvH0MqhBifQFIfGyrfq49SbDHr_pT9wdi1mHTIPFNX3RU0QFcKM0DrfoZFnSleH4EOVYjvL7UsD7UDHblcxxBvI66pMtYg7XcAaEw7cnCFCLLJ_hl-cDsuFJ-PE8V-_AuW5IAfA-=w1200-h855-no?authuser=0)

| Module | Based on | What it does | Placement |
|---|---|---|---|
| [Main module](https://sites.google.com/site/growboxguy/modules/main-module) | Arduino Mega2560 + ESP8266 | Switches AC power to the two PWM dimmed LED drivers, the dual speed fans and the 12V DC power brick powering all modules. Collects the readings of the other modules wirelessly and reports them to Google Sheets | Outside the grow box |
| Main module extension | Sensors on a UTP cable | Temperature, humidity and light sensors | Inside the grow box |
| [Reservoir module](https://sites.google.com/site/growboxguy/modules/reservoir-module) | Arduino Nano RF | Reservoir weight, water temperature, pH, TDS, and the air temperature and humidity around the reservoir | At the reservoir |
| [Hempy module](https://sites.google.com/site/growboxguy/modules/hempy-module) | Arduino Nano RF | Weighs the Hempy buckets and controls watering | At the buckets |
| [Aeroponics module](https://sites.google.com/site/growboxguy/modules/aero-module) | Arduino Nano RF | Measures the pressure and controls the high pressure pump, bypass solenoid and spray solenoids | At the aeroponics tote |

### Main module

![Main module](https://lh3.googleusercontent.com/pw/ACtC-3f9mNWcEYjtU5f1tdHX-KMrAYjO2jOn3d1OxBzmNKc2Ks3GEG6k4sIKgxc0RuagOZo2bk1hZBxS4kohtNuJ7_UDDagushsACgsxv-13qPD7kYhtlzTT3KzXf8dS6np45RzBocGLAsESsg74DEi4yTlV=w1200-h801-no?authuser=0)
![Main module circuit](https://docs.google.com/drawings/d/e/2PACX-1vRC9YnKQyRT-BbdW2CJempLox1jY8OYQcGt8fqEfR0KcsUc03bmKwdV0i7CHmldAey-ZC_nQ66AJLzg/pub?w=1221&h=896)

### Main module extension

Temperature, humidity and light sensors connected to the Main module via UTP cable. Placed inside the grow box.

![Main module extension](https://lh3.googleusercontent.com/pw/ACtC-3d0RY9H_sS4tyf9QsXPbRu4Dmo3j0MkfTi_iXFxKPSlXgyHFsKGfHFe1g0NQ0Vhz4qsiYNV4oVIYgt9rUr-bMQV9dXvcj3nk_4XGrgWVfTf-nATa9yZM1hk4IYu6m5Ze6bTE3ZDnEiA_IBzIqji3BDl=w1200-h801-no?authuser=0)

### Reservoir module

![Reservoir module](https://lh3.googleusercontent.com/pw/ACtC-3f2VaMcisIGxvBNdvfefVLztVS8ZZoiRN75YegEpFTWzUvLPIjvvQJEbDnwNDv7SrEL5GUPgjhy8asU0VALJWJWtYywP_0PrXSf4Sbr8mNe1UWMq12Ejylk7H2nVonGVy5qJL29gRUssHa5AtaVk5Xe=w1200-h801-no?authuser=0)
![Reservoir module circuit](https://docs.google.com/drawings/d/e/2PACX-1vSfzr-Qo707T3XRYzlI7oIvKwaRDy8id4djM5NCXVZ2nAKsX4DpJgrSdjnDUEpDk1D_JwWLpNoyjh_m/pub?w=1134&h=1025)

### Hempy module

The module controls two Hempy buckets: it weighs each bucket and waters it when the bucket dries out.

![Hempy module](https://lh3.googleusercontent.com/pw/ACtC-3dudHmGC8n4Kcgwcb-83gjC90rDndVKHWDJVZBVMnE6PNbyAThh4SHS5ZNTrKT6reoeZtoBUqaVVOZ6g1n4gIZ5182V9bFkOo8Whkh0aAA8t2sMvJTbO-WKcAyJIwn-IEUC7KWZ5bfSq27Xfs6glVSD=w1200-h801-no?authuser=0)
![Hempy module circuit](https://docs.google.com/drawings/d/e/2PACX-1vTWVrmTSdWCOkS6FvIopGMlXBbXineVb2dVuMd0gzMYfiOSRRxonShToh1yVhzlUk7z0l_m_4dmdzXK/pub?w=1402&h=1280)

### Aeroponics module

Works with or without a pressure tank: with a tank it refills and releases the pressure, without one it sprays straight from the pump.

![Aeroponics module](https://lh3.googleusercontent.com/pw/ACtC-3eiagyhv_J80jMzoPd-cynOjpfpJTxiGapRe3wNWmgyJnsxzGZbGnULGq9hxq6lds4vKPzBIYIhXW7J4ivQXb3hWxPlNT90PDObBekW19Pd2uMQFC2vSQevob1vP_xZd7tKOi5Ae9vfTJLv8udcrCRk=w1200-h801-no?authuser=0)
![Aeroponics module circuit](https://docs.google.com/drawings/d/e/2PACX-1vR9k1PyaGxHF96g6h5N584SenhRAB8ujhQGUOG13SG0zChlUi3Za6yuk8ebTwrvOvEnb6CUAJRhlvD3/pub?w=1082&h=1062)

## Components

Every part of the grow box is a C++ class in `Gbox420_Mega_Main_ESPHome`.

| Component | Hardware | Notes |
|---|---|---|
| `Lights` | AC relay (active LOW) and a PWM output driving a dimming optocoupler | Brightness 0-100%, ON/OFF timer, temporary dimming for 1-255 minutes |
| `Fan` | Two relays: power and speed | Speed 0 (off), 1 (low) or 2 (high) |
| `AirPump` | Relay (active LOW) | On / off |
| `DHTSensor` | DHT11 or DHT22 | Temperature and humidity, read every 5 seconds |
| `LightSensor` | LM393 module | Analog light level (0-1023) and a digital dark / light output |
| `PowerSensorV3` | PZEM004T V3.0 on a hardware serial port | Power, energy, voltage, current, frequency and power factor |
| `Sound` | Piezo buzzer | Queued on / off beeps as feedback, plus an easter egg melody |

## How it works

### Scheduling and reports

Components subscribe to queues in their constructor and the module calls them on a timer:

| Queue | Called | Used for |
|---|---|---|
| Refresh, 1 second | every second | Timers, dimming timeout, queued sounds, wireless sync requests |
| Refresh, 5 seconds | every 5 seconds | Sensor readings, wireless message exchange |
| Refresh, 1 minute | every minute | Re-applying relay states |
| Report | every 5 seconds on the Main module | A short JSON report of each component to the serial output |

Reports are compact JSON, for example `{"Lt1":{"S":"1","B":"80", ...}}`.

### Wireless link

The Main module talks to the Hempy, Aeroponics and Reservoir modules with nRF24L01+ radios:

* The Main module is always the transmitter. The module answers in the pre-cached acknowledgement (ACK) payload.
* A message is at most 32 bytes. The message structs are shared between the Main and the module in the `WirelessCommands_*.h` headers, so both sides always agree on the layout.
* An exchange starts with a Reset message, followed by a module command and the command packages. It stops early when a message is not acknowledged and is retried at the next refresh.
* Request flags (start watering, tare, spray now...) stay set until the module confirms them in its response.
* Commands are dropped while a module is offline, so they never fire hours later when it comes back.
* A change made on the website triggers an exchange within a second, otherwise the modules are polled every 5 seconds.
* The wireless address of each module is its name (`Hemp1`, `Aero1`, `Res1`).

### Remote commands

Components that can be controlled remotely handle commands named `Name_Command`, with an optional value. For example `Lt1_B` with the value `50` sets the brightness of the first light to 50%. Boolean values accept `1`, `on`, `true` or `yes`.

<details>
<summary>Command reference</summary>

| Component | Commands |
|---|---|
| Main module | `D` toggle debug, `U` toggle metric / imperial units, `R` report everything now, `RD` restore the default settings and restart |
| `Lights` (`Lt1`, `Lt2`) | `On`, `Of`, `S` (0/1), `TOn`, `TOf`, `T` (0/1), `OnH`, `OnM`, `OnT` (hhmm), `OfH`, `OfM`, `OfT` (hhmm), `D` toggle temporary dimming, `B` (0-100), `DD` (minutes) |
| `Fan` (`FanI`, `FanE`) | `O` off, `L` low speed, `H` high speed |
| `AirPump` (`Ap1`) | `On`, `Of`, `S` (0/1) |
| `Sound` (`Sound1`) | `E` (0/1, no value toggles), `EE` easter egg |
| Reservoir module (`Res1`) | `T` tare the reservoir scale, `TW` tare the waste reservoir scale |
| Aeroponics module (`Aero1`) | `SprayEn`, `SprayDis`, `SprayNow`, `SprayOff`, `PumpOn`, `PumpOff`, `PumpDis`, `Mix`, `T` tare, `Refill`, `Drain`; settings: `Dur`, `PMn`, `PMx`, `DI`, `NI`, `PS`, `PT`, `PP` |
| Hempy module (`Hemp1`) | Per bucket (`B1...` or `B2...`): `On`, `Off`, `Dis`, `TareB`, `TareDW`; settings: `WI`, `SW`, `MW`, `DT`, `ET`, `PS`, `T`, `D`. Example: `Hemp1_B1On` |

</details>

## Source code

The firmware is in `Gbox420_Mega_Main_ESPHome`. Everything derives from one small base class:

```
Common                       name, report(), refresh_Sec/FiveSec/Minute()
 |- Module                   queues of components, runs their report and refresh functions
 |   '- Module_Web           adds the command queue for remote commands
 |       '- MainModule       owns every component and the wireless transmitter
 |- Common_Web               interface: commandEvent() handles a remote command
 |   |- AeroModule_Web, HempyModule_Web, ReservoirModule_Web    wireless module proxies
 |   '- Lights_Web, Fan_Web, AirPump_Web, Sound_Web             components with remote commands
 '- Lights, Fan, AirPump, DHTSensor, LightSensor, PowerSensorV3, Sound    the components
```

Shared helpers (number to text conversions, unit conversions, parsing) are in `Helpers.h` / `Helpers.cpp`.

### Libraries

* RF24 (nRF24L01+ radio)
* Time (TimeLib)
* DHT sensor library
* Bonezegei_PZEM004T (PZEM004T V3.0 power sensor)

## Code documentation

The code documentation is generated with [Doxygen](https://www.doxygen.nl/) by a GitHub Action (`.github/workflows/doxygen.yml`) on every push to the `master` or `DEV` branch:

* `master` is published to the [site root](https://growboxguy.github.io/Gbox420/)
* `DEV` is published to the [DEV subfolder](https://growboxguy.github.io/Gbox420/DEV/)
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

* [Assembly guide](https://sites.google.com/site/growboxguy/)
* [GitHub](https://github.com/growboxguy/Gbox420)
* [Facebook](https://www.facebook.com/Gbox420-1495966037151416/)
* [Tumblr](https://www.tumblr.com/blog/growboxguy)
* [Twitter](https://twitter.com/growboxguy)
* [Patreon](https://www.patreon.com/growboxguy)
* [GrowBoxGuy@gmail.com](mailto:GrowBoxGuy@gmail.com)

Project made by [GrowBoxGuy](https://sites.google.com/site/growboxguy/).