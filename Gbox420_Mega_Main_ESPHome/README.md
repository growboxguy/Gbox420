# Main module

**Arduino Mega 2560 + ESP8266 (ESPHome): the brain of the grow box.**

The Main module switches the lights and fans, reads the grow box sensors and polls the wireless Hempy, Aeroponics and Reservoir modules. Everything it knows is printed to the serial port as one JSON line per component. An ESP8266 running ESPHome forwards those lines to Home Assistant and relays Home Assistant commands back.

**Data flow:** sensor reads → component formats JSON → Mega prints to serial → ESPHome fires `esphome.gbox_main_json` event → HA template sensor parses and updates the entity. Commands travel the reverse path with `CMD:<command>[:<value>]` (the `<value>` is optional). See the [data exchange guide](https://growboxguy.github.io/Gbox420/arduino/data-exchange.html#data-flow) and [DataExchangeSample.txt](DataExchangeSample.txt) for the full step-by-step and command reference.

The Flowering and Vegetative component mapping is described in the [tent specification](../README.md#tent-specification).

[Assembly guide](https://growboxguy.github.io/Gbox420/arduino/main-module.html) | [Code documentation](https://growboxguy.github.io/Gbox420/docs/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

## Data exchange reference

The complete source-verified reference is in the [data exchange guide](https://growboxguy.github.io/Gbox420/arduino/data-exchange.html).

| Connection | Format |
|---|---|
| Mega <-> ESPHome | `CMD:<command>[:<value>]`, `TIME:yyyy:mm:dd:hh:mm:ss`, JSON reports and log lines at 115200 baud |
| Mega <-> Nano modules | nRF24L01+ ACK payloads, maximum 32 bytes, one-byte `SequenceID`, packed little-endian fields |
| Nano serial monitor | Local JSON reports for monitoring only; Nanos do not accept serial `CMD:` or `TIME:` commands |

## What it controls

| Component | Class | Notes |
|---|---|---|
| 2x LED lights (`Lt1` flowering, `Lt2` vegetative) | `Lights` | Relay + PWM dimming, ON/OFF timer (works over midnight), temporary dimming |
| Internal fans (`Fan1` flowering, `Fan2` vegetative) and exhaust fan (`FanE`) | `Fan` | `Fan1`/`Fan2`: one relay, on/off. `FanE`: power + speed relays, off / low / high |
| Air pump (`Ap1`) | `AirPump` | Relay |
| Temperature and humidity (`DHT1`, `DHT2`, `DHT3`) | `DHTSensor` | DHT22 by default (DHT11/12/21 selectable in `Settings.h`); DHT1 flowering, DHT2 vegetative, DHT3 external |
| Light sensors (`Ls1`, `Ls2`) | `LightSensor` | LM393, analog level and a digital dark/light output; Ls1 flowering, Ls2 vegetative |
| Power meter (`Pow1`) | `PowerSensorV3` | PZEM004T **V3.0** on Serial2 |
| Buzzer (`Sound1`) | `Sound` | Feedback beeps |
| Hempy, Aeroponics, Reservoir | `HempyModule_Web`, `AeroModule_Web`, `ReservoirModule_Web` | Wireless proxies, see the module READMEs |

## Wiring

### Main module

![Main module](https://lh3.googleusercontent.com/pw/ACtC-3f9mNWcEYjtU5f1tdHX-KMrAYjO2jOn3d1OxBzmNKc2Ks3GEG6k4sIKgxc0RuagOZo2bk1hZBxS4kohtNuJ7_UDDagushsACgsxv-13qPD7kYhtlzTT3KzXf8dS6np45RzBocGLAsESsg74DEi4yTlV=w1200-h801-no?authuser=0)
![Main module circuit](https://docs.google.com/drawings/d/e/2PACX-1vRC9YnKQyRT-BbdW2CJempLox1jY8OYQcGt8fqEfR0KcsUc03bmKwdV0i7CHmldAey-ZC_nQ66AJLzg/pub?w=1221&h=896)

### Main module extension

Temperature, humidity and light sensors connected to the Main module via UTP cable. Placed inside the grow box.

![Main module extension](https://lh3.googleusercontent.com/pw/ACtC-3d0RY9H_sS4tyf9QsXPbRu4Dmo3j0MkfTi_iXFxKPSlXgyHFsKGfHFe1g0NQ0Vhz4qsiYNV4oVIYgt9rUr-bMQV9dXvcj3nk_4XGrgWVfTf-nATa9yZM1hk4IYu6m5Ze6bTE3ZDnEiA_IBzIqji3BDl=w1200-h801-no?authuser=0)

All pins are defined in `Settings.h`. Relays are **active LOW**.

> **LightSensor1 D0 was moved from port 4 to 6 (Arduino digital pin 6).** Port 4 is now assigned to DHT2.

| Device | Pin(s) |
|---|---|
| nRF24L01+ | CSN 49, CE 53, plus the Mega SPI pins (SCK 52, MOSI 51, MISO 50) |
| ESP8266 (ESPHome) | Serial0: Mega RX0 (0) / TX0 (1) |
| PZEM004T V3.0 | Serial2: RX2 (17) / TX2 (16), 9600 baud |
| DHT1 (flowering tent) | 3 |
| DHT2 (vegetative tent) | 4 |
| DHT3 (external) | 5 |
| Light sensor 1 (`Ls1`, flowering tent) | D0 on 6, A0 on A0 |
| Light sensor 2 (`Ls2`, vegetative tent) | D0 on 7, A0 on A1 |
| Buzzer (+) | 2 |
| Light 1 (flowering tent) | relay 29, dimming PWM 11 |
| Light 2 (vegetative tent) | relay 24, dimming PWM 12 |
| Internal fan 1 (`Fan1`, flowering tent) | power 25 (single-speed) |
| Internal fan 2 (`Fan2`, vegetative tent) | power 26 (single-speed) |
| Exhaust fan (`FanE`) | power 27, speed 28 |
| Air pump | 23 |

> **Serial0 is shared with the USB port.** Disconnect the ESP8266 from RX0/TX0 while uploading the sketch.
> The Mega TX is 5 V and the ESP8266 RX is 3.3 V: use a level shifter or a voltage divider.

## Installation

1. **ESP8266:** copy `ESPHome_MainESP.yaml` into ESPHome. Create these secrets: `mainesp_encryption_key`, `mainesp_wifi_ssid`, `mainesp_wifi_password`. Adjust the static IP block (or remove it) and flash.
2. **Mega:** open `Gbox420_Mega_Main_ESPHome.ino`, board *Arduino Mega or Mega 2560* (`arduino:avr:mega:cpu=atmega2560`). Libraries (the optional pinned profile is in `sketch.yaml`; the build scripts use the latest):
   * RF24
   * ArduinoThread
   * Time
   * DHT sensor library
   * Adafruit Unified Sensor
   * Bonezegei_PZEM004T
3. **Home Assistant:** copy `configuration_gbox420_main.yaml` next to `configuration.yaml` and add this package entry to `configuration.yaml`:

   ```yaml
   homeassistant:
     packages:
       gbox420: !include configuration_gbox420_main.yaml
   ```

   Import `HomeAssistant_Dashboard.yaml` as a dashboard. It needs these HACS cards: multiple-entity-row, fold-entity-row, numberbox-card, stack-in-card, decluttering-card, mini-graph-card and card-mod.

4. **Sensor alerts:** the same package file contains all alert helpers and automations. In the dashboard's **Alert controls** card, enter your Companion app device names as a comma-separated list in the **Send alerts to (devices)** field (for example `samsungs25,iphone,tablet`). The **Available devices** section (tap to expand) lists mobile devices with the Home Assistant app installed. The automation sends notifications to `notify.mobile_app_<device>` for each name. Make sure the corresponding `notify.mobile_app_<device>` services exist. Reload helpers, templates, and automations after installing the files.

## Sensor alerts

The imported dashboard has an **Alerts** tab. Sensor checks run continuously, and the alert summary sensor (`sensor.gbox420_alert_summary`) tracks out-of-range readings for each check whose **Enabled** switch is on. The HA and mobile notification switches do not change which readings are included.

The **HA notifications** switch (`input_boolean.gbox420_ha_notifications_enabled`) controls only the **persistent notification**:
- **On**: Creates or updates the persistent notification when there are unacknowledged alerts.
- **Off**: Dismisses the persistent notification.

The **Mobile notifications** switch (`input_boolean.gbox420_mobile_notifications_enabled`) controls only **mobile companion app notifications**:
- **On**: Sends mobile notifications to devices listed in the **Send alerts to (devices)** field when there are unacknowledged alerts.
- **Off**: Clears active mobile notifications.

Each row has optional numeric **Min** and **Max** text fields. Leave a field blank or enter `-` for no limit on that side; the dashboard displays `-` for an unset field. The alert summary card lists every enabled reading outside its range, showing **Above max** or **Below min** with the limit value. The summary sensor state is the number of out-of-range readings.

When there are unacknowledged alerts and **HA notifications** is on, the automation creates or updates a persistent notification. When there are unacknowledged alerts and **Mobile notifications** is on, it sends a tagged notification to each device listed in the **Send alerts to (devices)** field. It only sends a new mobile notification when the set of active alert codes changes (a new alert appears or an alert clears), not on every reading update. When there are no unacknowledged alerts, the automation dismisses the persistent notification and clears mobile notifications for the selected devices. Turning off **HA notifications** dismisses the persistent notification; turning off **Mobile notifications** clears active mobile notifications. Use **Acknowledge** to mark alerts as seen and **Reset defaults** to restore default limits. Companion app clearing depends on the app version and platform; keep the app recently used if clearing does not take effect immediately.

### Build scripts

From the repository root, build this module with `.\build.ps1 -Sketch Gbox420_Mega_Main_ESPHome` or `./build.sh Gbox420_Mega_Main_ESPHome`. Add `-Upload` to build all selected sketches first, then select each upload port interactively; `C) Cancel all uploads` stops the remaining uploads. See the [root README](https://github.com/growboxguy/Gbox420/blob/master/README.md#build-and-upload) for CLI, library, and `arduino:avr` core setup.

## Startup sequence

1. Disables the watchdog, starts Serial0 at **115200 baud** (must match the ESPHome UART).
2. Sets up the 1 s / 5 s / 1 min threads and the nRF24L01+ radio.
3. Creates the Main module and all components.
4. Asks ESPHome for the time (`Syncing time`) and waits up to 30 s, retrying every 5 s.
5. Enables the 8 s watchdog, logs `Main module running` and runs every refresh once.

| Thread | Does |
|---|---|
| every 1 s | Heartbeat LED, timers, dimming timeout, queued sounds, urgent wireless syncs |
| every 5 s | Sensor readings, **wireless exchange with all modules**, JSON reports |
| every 1 min | Re-applies relay states, checks the radio, requests the time if unset, saves changed settings to the EEPROM |

## Serial protocol (Mega <-> ESPHome)

One message per line, printable ASCII only, 115200 baud.

| Direction | Line | Meaning |
|---|---|---|
| Mega -> ESP | `{...}` | A JSON report. ESPHome fires the Home Assistant event `esphome.gbox_main_json` |
| Mega -> ESP | any other text | A log message, event `esphome.gbox_main_message` |
| Mega -> ESP | `Syncing time` | Asks ESPHome to send the time |
| ESP -> Mega | `TIME:yyyy:mm:dd:hh:mm:ss` | Sets the clock (year must be 2020 or later) |
| ESP -> Mega | `CMD:<command>[:<value>]` | Runs a command, for example `CMD:Lt1_B:75`. The `<value>` part is optional — omit it for simple toggle/action commands like `CMD:Lt1_On` |

See [DataExchangeSample.txt](DataExchangeSample.txt) for the complete command and data format reference.

Incoming lines longer than 127 characters, or containing control characters, are dropped. ESPHome resends the time every 24 hours.

From Home Assistant call the action `esphome.mainesp_send_command` with `command` and `data`.

## Commands

Commands are named `Name_Command`. Boolean values accept `1`, `on`, `true` or `yes`. An unknown command is always logged as `Unknown command: ...`.

| Target | Commands |
|---|---|
| `Main1` | `D` toggle debug, `U` toggle metric/imperial, `R` report everything now, `RD` restore the default settings and restart |
| `Lt1`, `Lt2` | `On`, `Of`, `S` (0/1), `TOn`, `TOf`, `T` (0/1), `OnH`, `OnM`, `OnT` (hhmm), `OfH`, `OfM`, `OfT` (hhmm), `D` toggle temporary dimming, `B` (0-100), `DD` (1-255 minutes), `DL` (temporary dimming level, 0-100) |
| `Fan1`, `Fan2`, `FanE` | `O` off, `L` on/low, `H` high (two-speed only; single-speed fans turn on for either `L` or `H`) |
| `Ap1` | `On`, `Of`, `S` (0/1) |
| `Sound1` | `E` (0/1, no value toggles) |
| `Hemp1`, `Aero1`, `Res1` | See the module READMEs |

## JSON reports

Every component reports every 5 seconds, for example:

```json
{"Main1":{"M":"1","D":"0","T":"2026/12/20-14:30:05","R":"3180"}}
{"Lt1":{"S":"1","CB":"75","B":"75","T":"1","On":"04:20","Of":"16:20","DD":"10","DL":"50"}}
{"Fan1":{"S":"1"}}
{"Fan2":{"S":"1"}}
{"FanE":{"S":"1"}}
{"DHT1":{"T":"24.50","H":"55.00"}}
{"DHT2":{"T":"24.10","H":"56.00"}}
{"DHT3":{"T":"22.80","H":"48.00"}}
{"Ls1":{"R":"512","D":"0"}}
{"Ls2":{"R":"256","D":"1"}}
{"Pow1":{"P":"180.00","E":"12.30","V":"230.00","C":"0.80","F":"50.00","PF":"0.99"}}
```

| Report | Fields |
|---|---|
| `Main1` | `M` metric (1) / imperial (0), `D` debug, `T` clock, `R` free RAM in bytes |
| `Lt1`/`Lt2` | `S` on/off, `CB` current brightness, `B` target brightness, `T` timer, `On`/`Of` timer times, `DD` dim duration, `DL` temporary dimming level |
| `Fan1`/`Fan2`/`FanE` | `S` speed: 0 off, 1 on/low, 2 high (two-speed only) |
| `Ap1`, `Sound1` | `S` state |
| `DHT1`/`DHT2`/`DHT3` | `T` temperature, `H` humidity |
| `Ls1`/`Ls2` | `R` analog reading (0-1023), `D` dark (1) / bright (0) |
| `Pow1` | `P` W, `E` kWh, `V` V, `C` A, `F` Hz, `PF` power factor |
| `Hemp1_B1`, `Hemp1_B2` | Wireless-proxy bucket reports; bucket-specific keys include `H1`/`H2`, `P1`/`P2`, `PS1`/`PS2`, `PT1`/`PT2`, `D1`/`D2`, `WB1`/`WB2`, `DW1`/`DW2`, `WW1`/`WW2`, `WI1`/`WI2`, `SW1`/`SW2`, `MW1`/`MW2`, `ET1`/`ET2`, `OT1`/`OT2` |
| `Aero1` | Wireless-proxy report: `S`, `P`, `W`, `Ma`, `Mi`, `AS`, `LS`, `PSt`, `PS`, `PT`, `PP`, `SE`, `D`, `DI`, `NI` |
| `Res1` | Wireless-proxy report: `S`, `P`, `T`, `W`, `WR`, `WT` |

These proxy reports differ from the individual JSON reports printed by a Nano's local serial monitor. An invalid sensor reading is reported as `-1.00`.

## Settings and EEPROM

* Defaults are in `Settings.h` and are stored in the EEPROM. The Main module settings layout version is currently **5**.
* Changing a default in the file does **not** change the stored value. Increase `Version` after changing the `Settings` struct, or send `Main1_RD`.
* A recognized command that is handled by a component marks the settings as changed and they are saved within a minute (only the changed bytes are written). Unknown commands do not mark settings as changed.
* `Metric` and `Debug` are stored too.

### Units

`Main1_U` flips the Metric flag, and the flag is also sent to the modules. Temperature and pressure readings follow the selected units. Weight values remain in the scale's calibrated units and are not numerically converted; only the unit label changes where a unit is included. **Stored setpoints are not converted either**: a 7 bar max pressure becomes 7 psi. Re-enter the setpoints after switching.

## Wireless

The Main module is always the transmitter (250 kbps, 16 bit CRC, max power, ACK payloads). Each module has a pipe address that equals its name: `Hemp1`, `Aero1`, `Res1`. These must match `WirelessChannel` in the module sketches. A module is shown as OFFLINE after 65 s without a response, and commands for an offline module are dropped. Every minute the radio is checked and re-initialized if it stopped responding.

## Troubleshooting

| Symptom | Check |
|---|---|
| Clock shows `NOT SET` / `NOT SYNCED` | ESPHome has no time from Home Assistant yet. The Mega retries every minute |
| `Wireless transceiver not detected` | nRF24L01+ wiring, 3.3 V supply (add a 10 uF capacitor across the radio power pins) |
| Module `OFFLINE` | Pipe address mismatch, radio range, module power |
| No data in Home Assistant | UART wiring (TX/RX crossed), 115200 baud on both sides, `esphome.gbox_main_json` events in Developer Tools |
| `Unknown command` in the log | The command name or the module prefix is wrong |
| Upload fails | Disconnect the ESP8266 from RX0/TX0 |
