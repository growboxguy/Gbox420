# Reservoir module

**Arduino Nano RF: keeps an eye on the nutrient solution.**

Measures the pH, TDS (nutrient concentration) and temperature of the reservoir, the weight of the reservoir and of the waste reservoir, and the air temperature and humidity around it. It is read-only apart from the scale tare. It exchanges data with the [Main module](../Gbox420_Mega_Main_ESPHome/README.md) over an nRF24L01+ radio.

[Assembly guide](https://growboxguy.github.io/Gbox420/arduino/reservoir-module.html) | [Code documentation](https://growboxguy.github.io/Gbox420/docs/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

## Data exchange reference

The complete packet and JSON reference is in the [data exchange guide](https://growboxguy.github.io/Gbox420/arduino/data-exchange.html#reservoir).

The Nano does not accept serial `CMD:` or `TIME:` commands. Its local serial JSON reports are for monitoring; the Main module receives readings and command confirmations through wireless ACK payloads.

## Hardware

* Arduino Nano RF (or a Nano with an external nRF24L01+)
* Analog pH sensor
* Analog TDS sensor
* DS18B20 waterproof temperature sensor
* DHT22 (air temperature and humidity)
* 2x HX711 + load cell (reservoir and waste reservoir)
* Piezo buzzer

### Reservoir module

![Reservoir module](https://lh3.googleusercontent.com/pw/ACtC-3f2VaMcisIGxvBNdvfefVLztVS8ZZoiRN75YegEpFTWzUvLPIjvvQJEbDnwNDv7SrEL5GUPgjhy8asU0VALJWJWtYywP_0PrXSf4Sbr8mNe1UWMq12Ejylk7H2nVonGVy5qJL29gRUssHa5AtaVk5Xe=w1200-h801-no?authuser=0)
![Reservoir module circuit](https://docs.google.com/drawings/d/e/2PACX-1vSfzr-Qo707T3XRYzlI7oIvKwaRDy8id4djM5NCXVZ2nAKsX4DpJgrSdjnDUEpDk1D_JwWLpNoyjh_m/pub?w=1134&h=1025)

### Pins (`Settings.h`)

| Device | Pin |
|---|---|
| nRF24L01+ | CSN 9, CE 10 (pipe address `Res1`) |
| pH sensor (Po) | A0 |
| TDS sensor (A) | A1 |
| TDS sensor power (+) | A2 (powered only while reading) |
| DS18B20 data | 4 |
| DHT22 data | 3 |
| Reservoir scale (HX711) | DT 5, SCK 6 |
| Waste reservoir scale (HX711) | DT A3, SCK A4 |
| Buzzer (+) | 2 |

## Installation

Board: *Arduino Nano*, ATmega328P (`arduino:avr:nano:cpu=atmega328`). Clone Nanos with the old bootloader need *ATmega328P (Old Bootloader)*. Libraries (the optional pinned profile is in `sketch.yaml`; the build scripts use the latest):

* RF24
* ArduinoThread
* Time
* HX711
* DHT sensor library and Adafruit Unified Sensor
* OneWire
* DallasTemperature

Open `Gbox420_Nano_Reservoir.ino` and upload. The serial monitor (115200 baud) shows the module log.

### Build scripts

From the repository root, build this module with `.\build.ps1 -Sketch Gbox420_Nano_Reservoir` or `./build.sh Gbox420_Nano_Reservoir`. Add `-Upload` to build all selected sketches first, then select each upload port interactively; `C) Cancel all uploads` stops the remaining uploads. See the [root README](https://github.com/growboxguy/Gbox420/blob/master/README.md#build-and-upload) for CLI, library, and `arduino:avr` core setup.

## Measurements

| Sensor | Read | Notes |
|---|---|---|
| pH | every 5 s | Average of 10 analog readings. `pH = Slope * reading + Intercept`, limited to -9.99..9.99 |
| TDS | every 1 min | The sensor is powered only for the reading (it disturbs the pH sensor otherwise). Compensated for the water temperature. Limited to +/-9999.99 ppm |
| Water temperature | every 5 s | DS18B20, non-blocking. A disconnected sensor is reported as NaN |
| Air temperature, humidity | every 5 s | DHT22 |
| Weights | every 5 s | Keeps the last value when an HX711 does not answer |

The temperature unit follows the Metric setting. Text formatting reports an invalid reading as `-1.00`; the wireless response contains the raw `NaN` value.

### Calibration

* **pH:** update `Slope` and `Intercept` in `Settings.h` for your own probe (calibrate with pH 4.0 and 7.0 buffer solutions).
* **Scales:** put the `Offset` and `Scale` values into `Settings.h` (the link is in the comment next to each sensor). The tare commands below re-zero a scale.

## Settings and EEPROM

Settings are stored in the EEPROM and survive reboots. After changing the `Settings` struct increase `Version` (currently `1`) so the stored values are replaced with the new defaults. Changes to referenced settings update the in-memory values but are not automatically saved to the EEPROM; call `saveSettings(ModuleSettings)` explicitly when persistence is required.

## Wireless protocol

The Main module sends three messages per exchange and the module answers each one in the pre-loaded ACK payload (see `WirelessCommands_Reservoir.h`):

| Message | Short name | Nano ACK | Content |
|---|---|---|---|
| Reset | `RR` | `RMR1` | Starts/resets the exchange |
| Module command | `RMC1` | `RMR1` | Time, Debug, Metric, serial log flags |
| Command | `RC1` | `RR1` | Tare requests for the two scales |

Sequence IDs are `RMC1`=0, `RMR1`=1, `RC1`=2, `RR1`=3, and `RR`=4. Packed sizes are 12/2 bytes for `RMC1`/`RMR1`, 3 bytes for `RC1`, 31 bytes for `RR1`, and 1 byte for `RR`.

The response carries all readings (pH, TDS, both weights, water and air temperature, humidity) in one 31 byte message. Request flags stay set until the module confirms them. A clock received before 2026-04-20 is ignored. If no exchange completes within 60 s, the radio is re-initialized.

## Commands

Send them to `Res1_<command>`:

| Command | Does |
|---|---|
| `T` | Tare the reservoir scale (empty the reservoir first) |
| `TW` | Tare the waste reservoir scale (empty it first) |

## JSON reports (every 5 s)

### Nano local serial reports

The Nano prints one JSON object per component to its local serial monitor. These reports are for monitoring; the Main module receives the corresponding data wirelessly.

| Report | Fields |
|---|---|
| `Sound1` | `S` sound enabled |
| `DHT1` | `T` air temperature, `H` humidity |
| `WTemp1` | `T` water temperature |
| `PHSen1` | `P` pH |
| `TDS1` | `T` TDS in ppm |
| `WeightWR` | `W` waste reservoir weight |
| `Weight1` | `W` reservoir weight |

### Main module wireless-proxy report

The Main module prints the combined `Res1` report:

| Key | Meaning |
|---|---|
| `S` | Module online (1) / offline (0) |
| `P` | pH |
| `T` | TDS in ppm |
| `W` | Reservoir weight |
| `WR` | Waste reservoir weight |
| `WT` | Water temperature |
| `AT` | Air temperature around the reservoir |
| `H` | Air humidity around the reservoir |

The response uses the temperature unit selected by `Metric`.

## Troubleshooting

| Symptom | Check |
|---|---|
| pH jumps around | Keep the pH and TDS probes apart, check the probe calibration |
| TDS reads 0 | Power pin A2 and signal pin A1 wiring |
| Water temperature NaN or -1.00 | DS18B20 wiring and the 4.7 kOhm pull-up on the data line |
| Module stays OFFLINE | Pipe address `Res1` must match the Main module, radio range |
| Scale reads wrong | Re-calibrate `Offset` and `Scale`, then `T` / `TW`; call `saveSettings(ModuleSettings)` explicitly if they should survive a reboot |
