# Aeroponics module

**Arduino Nano RF: sprays the roots of an aeroponics tote and keeps the pressure tank charged.**

The module runs on its own: it times the sprays, watches the tank pressure and drives the high pressure pump, the bypass solenoid and the spray solenoid. It exchanges data with the [Main module](README_Main.md) over an nRF24L01+ radio, and keeps working if the link is lost.

[Assembly guide](https://sites.google.com/site/growboxguy/modules/aero-module) | [Code documentation](https://growboxguy.github.io/Gbox420/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

> This firmware is the **pressure tank** variant. Spraying stops if the module is disabled, and plants dry out within hours. Check the module status regularly.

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

Board: *Arduino Nano*, processor ATmega328P (`arduino:avr:nano:cpu=atmega328`). Clone Nanos with the old bootloader need *ATmega328P (Old Bootloader)*. Libraries (pinned in `sketch.yaml`):

* RF24 1.4.10
* ArduinoThread 2.1.1
* Time 1.6.1
* HX711 Arduino Library 0.7.5
* movingAvg 2.3.1

Open `Gbox420_Nano_Aero.ino` and upload. The serial monitor (115200 baud) shows the module log.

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

`SPRAY` and `STOPSPRAY` run from a 100 ms thread for precise timing. A spray started with `SprayNow` while the module is disabled is a **one-shot**: the module returns to `DISABLED` afterwards.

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
| Solenoid closing delay | 600 ms |

The Main module pushes its own copy of the settings at every exchange, so the **Main values win** once the link is up. The values above only apply until the first contact. `SprayEnabled` is not saved: spraying resumes after a reset.

## Settings and EEPROM

Settings are stored in the EEPROM and survive reboots. After changing the `Settings` struct increase `Version` (currently `10`) so the stored values are replaced with the new defaults. Calibrate the pressure sensor (`Offset`, `Ratio`) and the weight sensor (`Offset`, `Scale`) in `Settings.h`.

## Wireless protocol

The Main module sends four messages per exchange and the module answers each one in the pre-loaded ACK payload (see `WirelessCommands_Aero.h`):

| Message | Short name | Content |
|---|---|---|
| Reset | `AR` | Starts the exchange |
| Module command | `AMC1` | Time, Debug, Metric, serial log flags |
| Command 1 | `AC1` | Day mode, duration, intervals, min/max pressure, spray requests |
| Command 2 | `AC2` | Pump speed, timeout, priming, pump/mix/refill/drain/tare requests |

Request flags (spray now, tare...) stay set until the module confirms them. A clock received before 2020 is ignored. If no exchange completes within 65 s, the radio is re-initialized.

## Commands

Send them to `Aero1_<command>` (for example `Aero1_SprayNow`):

| Command | Does |
|---|---|
| `SprayEn` / `SprayDis` | Enable / disable the spray cycle |
| `SprayNow` / `SprayOff` | Spray immediately / stop |
| `PumpOn` | Refills the tank |
| `PumpOff` | Stops the pump and re-enables it |
| `PumpDis` | Disables the pump |
| `Mix` | Mixes the reservoir |
| `Refill` / `Drain` | Refill / drain the pressure tank |
| `T` | Tare the weight sensor |
| `Dur` | Spray duration, 0-10 s |
| `PMn` / `PMx` | Min / max pressure (0-8 bar or 0-116 psi, min must stay below max) |
| `DI` / `NI` | Day / night interval, 1-1440 min |
| `PS` | Pump speed, 0-100 % |
| `PT` | Pump timeout, 0-600 s |
| `PP` | Priming time, 0-600 s |

## JSON report (every 5 s, `Aero1`)

| Key | Meaning |
|---|---|
| `S` | Module online (1) / offline (0) |
| `TP` | Pressure tank present |
| `P` | Tank pressure |
| `W` | Tote weight |
| `Ma` / `Mi` | Max / min pressure |
| `AS` | Controller state (table above) |
| `LS` | Pressure at the end of the last spray |
| `PSt` | Pump state (0-7) |
| `PS` / `PT` / `PP` | Pump speed / timeout / priming time |
| `SE` | Spray enabled |
| `D` / `DI` / `NI` | Duration / day interval / night interval |

## Troubleshooting

| Symptom | Check |
|---|---|
| `nRF24L01+ not responding` | Radio wiring and 3.3 V supply |
| Module stays OFFLINE | Pipe address `Aero1` must match the Main module, radio range |
| Pump never starts | Pump state is `DISABLED` after a timeout: send `PumpOff` to re-enable |
| Tank never fills | Pressure sensor `Offset`/`Ratio` calibration, pump timeout too short |
| Random resets | Watchdog (8 s): look for blocking code or a missing HX711 |
