# Aeroponics module

**Arduino Nano RF: sprays the roots of an aeroponics tote and keeps the pressure tank charged.**

The module runs on its own: it times the sprays, watches the tank pressure and drives the high pressure pump, the bypass solenoid and the spray solenoid. It exchanges data with the [Main module](../Gbox420_Mega_Main_ESPHome/README.md) over an nRF24L01+ radio, and keeps working if the link is lost.

[Assembly guide](https://growboxguy.github.io/Gbox420/aeroponics/aero-module.html) | [Code documentation](https://growboxguy.github.io/Gbox420/docs/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

> This firmware is the **pressure tank** variant. Spraying stops if the module is disabled, and plants dry out within hours. Check the module status regularly.

## Data exchange reference

The complete packet and JSON reference is in the [data exchange guide](https://growboxguy.github.io/Gbox420/arduino/data-exchange.html#aero).

The Nano does not accept serial `CMD:` or `TIME:` commands. Its local serial JSON reports are for monitoring; the Main module receives readings and command confirmations through wireless ACK payloads.

## Hardware

* Arduino Nano RF (or a Nano with an external nRF24L01+; CSN 9 and CE 10 are pre-wired on the RF-Nano)
* Pressure sensor (0.5-4.5 V analog)
* High pressure diaphragm pump on a **MOSFET** (PWM speed control)
* Bypass solenoid and spray solenoid (relay or MOSFET)
* HX711 + load cell under the tote
* Piezo buzzer

### Aeroponics module
![Aeroponics module](https://lh3.googleusercontent.com/pw/ACtC-3eiagyhv_J80jMzoPd-cynOjpfpJTxiGapRe3wNWmgyJnsxzGZbGnULGq9hxq6lds4vKPzBIYIhXW7J4ivQXb3hWxPlNT90PDObBekW19Pd2uMQFC2vSQevob1vP_xZd7tKOi5Ae9vfTJLv8udcrCRk=w1200-h801-no?authuser=0)
![Aeroponics module circuit](https://docs.google.com/drawings/d/e/2PACX-1vR9k1PyaGxHF96g6h5N584SenhRAB8ujhQGUOG13SG0zChlUi3Za6yuk8ebTwrvOvEnb6CUAJRhlvD3/pub?w=1082&h=1062)


### Pins (`Settings.h`)

| Device | Pin |
|---|---|
| nRF24L01+ | CSN 9, CE 10 (pipe address `Aero1`) |
| Pressure sensor signal | A7 |
| Pump (PWM) | 3 |
| Bypass solenoid | 4 (negative logic, LOW = on) |
| Spray solenoid | 5 (negative logic, LOW = on) |
| HX711 | DT A0, SCK A1 |
| Buzzer (+) | 2 |

## Installation

Board: *Arduino Nano*, processor ATmega328P (`arduino:avr:nano:cpu=atmega328`). Boards with the old bootloader need *ATmega328P (Old Bootloader)*. Libraries (the optional pinned profile is in `sketch.yaml`; the build scripts use the latest):

* RF24
* ArduinoThread
* Time
* HX711
* movingAvg

Open `Gbox420_Nano_Aero.ino` and upload. The serial monitor (115200 baud) shows the module log.

### Build scripts

From the repository root, build this module with `.\build.ps1 -Sketch Gbox420_Nano_Aero` or `./build.sh Gbox420_Nano_Aero`. Add `-Upload` to build all selected sketches first, then select each upload port interactively; `C) Cancel all uploads` stops the remaining uploads. See the [root README](https://github.com/growboxguy/Gbox420/blob/master/README.md#build-and-upload) for CLI, library, and `arduino:avr` core setup.

## How the spraying works

The tank controller is a state machine:

| # | State | What happens |
|---|---|---|
| 0 | `DISABLED` | No spraying and no pressure monitoring |
| 1 | `IDLE` | Waits for the next spray (`DayInterval` / `NightInterval`), refills the tank when the pressure drops below `MinPressure` |
| 2 | `SPRAY` | Spray solenoid open for `Duration` seconds |
| 3 | `STOPSPRAY` | Waits for the spray solenoid to close |
| 4 | `RELEASE` | Opens the bypass to blow off the remaining pressure |
| 5 | `REFILL` | Pump runs until `MaxPressure` is reached (or the pump times out) |
| 6 | `DRAIN` | Drains the tank through the spray and bypass solenoids |
| 7 | `MIX` | Pump and bypass circulate the reservoir until the pump timeout |

`SPRAY` and `STOPSPRAY` run from a 100 ms thread for precise timing. A `SprayNow` request while the module is disabled starts the spray sequence and re-enables the spray cycle; use `SprayDis` to disable the cycle.

The pump has its own state machine (`DISABLED`, `IDLE`, `PRIMING`, `RUNNING`, `BLOWOFF`, `MIX`, `BYPASSCLOSE`, `BYPASSOPEN`: 0-7). Safety limits: the pump stops after `PumpTimeOut`, and the bypass closes itself after `BypassSolenoidMaxOpenTime`.

**Day or night interval:** the Main module sends `DayMode`, which is true when any light is on or the light sensor sees light.

### Defaults

| Setting | Default |
|---|---|
| Spray duration | 1 s |
| Min / max pressure | 5 / 7 bar |
| Day / night interval | 6 / 10 min |
| Pump speed (PWM limits) | 70 % (30-100 %) |
| Pump timeout / priming / blow off | 420 s / 10 s / 3 s |
| Maximum bypass open time | 180 s |
| Spray / bypass closing delay | 600 ms / 600 ms |

The Main module pushes its configurable spray duration, pressure limits, day/night intervals, and pump speed/timeout/priming settings at every exchange, so those **Main values win** once the link is up. Local calibration and other local pump settings are not sent by this proxy. Wireless changes to `SprayEnabled` are saved to the EEPROM at the next one-minute refresh, so a disabled spray cycle stays disabled after a reset.

## Settings and EEPROM

Settings are stored in the EEPROM and survive reboots. Changing a default in `Settings.h` does not change values already stored. After changing the `Settings` struct, increase `Version` (currently `1`) so the stored layout is replaced with the sketch defaults. Calibrate the pressure sensor (`Offset`, `Ratio`) and the weight sensor (`Offset`, `Scale`) in `Settings.h`. Wireless changes are written to the in-memory settings and saved to the EEPROM at the next one-minute refresh; `saveSettings()` only writes the bytes that changed.

## Wireless protocol

When the link is up, the Main module sends Reset, a module command, command 1 and command 2. The Nano answers each message in the pre-loaded ACK payload; an exchange stops early if a message is not acknowledged (see `src/WirelessCommands_Aero.h`):

| Message | Short name | Nano ACK | Content |
|---|---|---|---|
| Reset | `AR` | `AMR1` | Starts/resets the exchange |
| Module command | `AMC1` | `AMR1` | Time, Debug, Metric, serial log flags |
| Command 1 | `AC1` | `AR1` | Day mode, duration, intervals, min/max pressure, spray requests |
| Command 2 | `AC2` | `AR2` | Pump speed, priming, timeout, pump/mix/refill/drain/tare requests |

Sequence IDs are `AMC1`=0, `AMR1`=1, `AC1`=2, `AR1`=3, `AC2`=4, `AR2`=5, and `AR`=6. Packed sizes are 12/2 bytes for `AMC1`/`AMR1`, 22/20 bytes for `AC1`/`AR1`, and 13/8 bytes for `AC2`/`AR2`; the Main module pads transmitted packets to the 32-byte radio payload.

Request flags (spray now, tare...) stay set until the module confirms them. The Nano does not accept a received clock before 2026-04-20 (`MinValidTime`). It re-initializes its radio after 60 s without a completed exchange; the Main module marks the module offline after 65 s without a successful first Aeroponics response (`AR1`).

## Commands

The Nano sketch does not parse serial `Aero1_*` commands. The Main module accepts them and forwards the corresponding fields wirelessly; see the [Main module command reference](../Gbox420_Mega_Main_ESPHome/README.md#commands). On the Nano, the commands are the fields in `AeroCommand_P1` and `AeroCommand_P2` (`src/WirelessCommands_Aero.h`).

| Main command (`Aero1_...`) | Does |
|---|---|
| `SprayEn` / `SprayDis` | Enable / disable the spray cycle |
| `SprayNow` / `SprayOff` | Spray immediately / stop or cancel the current operation |
| `PumpOn` | Refills the tank |
| `PumpOff` | Stops the pump and re-enables it |
| `PumpDis` | Disables the pump |
| `Mix` | Mixes the reservoir |
| `Refill` / `Drain` | Refill / drain the pressure tank |
| `T` | Tare the weight sensor |
| `Dur` | Spray duration; Main accepts 0-10 s, Nano ignores values <= 0 |
| `PMn` / `PMx` | Min / max pressure; Main accepts 0-8 bar or 0-116 psi, min must stay below max; Nano ignores values <= 0 |
| `DI` / `NI` | Day / night interval, 1-1440 min |
| `PS` | Pump speed, 0-100 % |
| `PT` | Pump timeout; Main accepts 0-600 s, Nano ignores values <= 0 |
| `PP` | Priming time; Main accepts 0-600 s, Nano ignores values <= 0 |

## JSON reports (every 5 s)

The Nano sketch prints one JSON line per component: `Sound1`, `Pres1`, `Pump1`, `Weight1` and `Aero1`. The Main module prints a combined `Aero1` report for Home Assistant; its keys are different from the Nano's `Aero1` component report.

| Report | Fields |
|---|---|
| `Sound1` (Nano) | `S` sound enabled (1/0) |
| `Pres1` (Nano) | `P` latest tank pressure |
| `Pump1` (Nano) | `S` pump state number, `T` pump timeout (s), `P` priming time (s) |
| `Weight1` (Nano) | `W` tote weight |
| `Aero1` (Nano) | `S` controller state number, `LS` pressure at end of last spray, `Mn` / `Mx` min / max pressure, `SE` spray enabled, `DM` day mode, `D` duration, `DI` / `NI` day / night interval |
| `Aero1` (Main) | `S` online (1) / offline (0), `P` pressure, `W` weight, `Ma` / `Mi` max / min pressure, `AS` controller state, `LS` last spray pressure, `PSt` pump state, `PS` pump speed, `PT` pump timeout, `PP` priming time, `SE` spray enabled, `D` duration, `DI` / `NI` day / night interval |

All values are reported as strings. Pressure formatting follows the selected metric or imperial units; weight is reported in the scale's calibrated units, without a separate `Metric` conversion in this sketch.

## Troubleshooting

| Symptom | Check |
|---|---|
| `nRF24L01+ not responding` | Radio wiring and 3.3 V supply |
| Module stays OFFLINE | Pipe address `Aero1` must match the Main module, radio range |
| Pump never starts | Pump state is `DISABLED` after a timeout: send `Aero1_PumpOff` through the Main module to re-enable |
| Tank never fills | Pressure sensor `Offset`/`Ratio` calibration, pump timeout too short |
| Random resets | Watchdog (8 s): check for blocking code; a missing HX711 has a 500 ms read timeout |
