# Hempy module

**Arduino Nano RF: weighs two Hempy buckets and waters them when they dry out.**

Each bucket sits on a load cell. The module waters a bucket when its weight falls to the *dry weight*, waits for the runoff to drain, and only stops watering when enough water has actually drained out of the bucket. It runs on its own and exchanges data with the [Main module](README_Main.md) over an nRF24L01+ radio.

[Assembly guide](https://sites.google.com/site/growboxguy/modules/hempy-module) | [Code documentation](https://growboxguy.github.io/Gbox420/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

## Hardware

* Arduino Nano RF (or a Nano with an external nRF24L01+)
* 2x HX711 + load cell platform
* 2x water pump on a **MOSFET** (PWM speed control)
* Piezo buzzer

### Hempy module
![Hempy module](https://lh3.googleusercontent.com/pw/ACtC-3dudHmGC8n4Kcgwcb-83gjC90rDndVKHWDJVZBVMnE6PNbyAThh4SHS5ZNTrKT6reoeZtoBUqaVVOZ6g1n4gIZ5182V9bFkOo8Whkh0aAA8t2sMvJTbO-WKcAyJIwn-IEUC7KWZ5bfSq27Xfs6glVSD=w1200-h801-no?authuser=0)
![Hempy module circuit](https://docs.google.com/drawings/d/e/2PACX-1vTWVrmTSdWCOkS6FvIopGMlXBbXineVb2dVuMd0gzMYfiOSRRxonShToh1yVhzlUk7z0l_m_4dmdzXK/pub?w=1402&h=1280)

### Pins (`Settings.h`)

| Device | Pin |
|---|---|
| nRF24L01+ | CSN 9, CE 10 (pipe address `Hemp1`) |
| Bucket 1 weight (HX711) | DT 4, SCK 6 |
| Bucket 2 weight (HX711) | DT 7, SCK 8 |
| Pump 1 (PWM) | 3 |
| Pump 2 (PWM) | 5 |
| Buzzer (+) | 2 |

## Installation

Board: *Arduino Nano*, ATmega328P (`arduino:avr:nano:cpu=atmega328`). Clone Nanos with the old bootloader need *ATmega328P (Old Bootloader)*. Libraries (pinned in `sketch.yaml`):

* RF24 1.4.10
* ArduinoThread 2.1.1
* Time 1.6.1
* HX711 Arduino Library 0.7.5

Open `Gbox420_Nano_Hempy.ino` and upload. The serial monitor (115200 baud) shows the module log. Calibrate each scale and put the `Offset` and `Scale` values into `Settings.h` (the link is in the comment next to each sensor).

## Watering logic

| # | State | What happens |
|---|---|---|
| 0 | `DISABLED` | Watering is off |
| 1 | `IDLE` | Waits until the bucket weight drops to the **dry weight** |
| 2 | `WATERING` | Pump runs until `WateringIncrement` of water was added |
| 3 | `DRAINING` | Waits `DrainWaitTime` and measures how much weight left the bucket |
| 4 | `DRY` | Watering failed (pump timeout or pump failure). Returns to `IDLE` once the bucket was refilled by hand |

After draining, the weight lost is added up. If it reached `DrainTargetWeight`, watering is complete: the **wet weight** is measured and the next dry weight becomes `WetWeight - EvaporationTarget` (never below `StartWeight`). Otherwise another watering cycle starts. Watering also stops when the bucket reaches `MaxWeight`.

Until the first watering the dry weight is `StartWeight`. No waste scale is needed: the drained amount is measured from the weight of the bucket itself.

Safety: a pump stops after its timeout, and the total pump time of one watering is limited by `WateringTimeLimit` (module setting, not changeable remotely).

### Defaults

| Setting | Module default | Main module default (wins once the link is up) |
|---|---|---|
| Start weight | 18 kg | 16 kg |
| Watering increment | 0.1 kg | 0.3 kg |
| Evaporation target | 0.4 kg | 0.4 kg |
| Drain target | 0.1 kg | 0.1 kg |
| Max weight | 20 kg | 20 kg |
| Drain wait | 180 s | 300 s |
| Pump timeout | 30 s | 60 s |
| Pump speed | 100 % (limits 30-100 %) | 35 % |

## Settings and EEPROM

Settings are stored in the EEPROM and survive reboots. After changing the `Settings` struct increase `Version` (currently `20`) so the stored values are replaced with the new defaults. The Main module pushes its own copy of the settings at every exchange.

## Wireless protocol

The Main module sends six messages per exchange, the module answers each one in the pre-loaded ACK payload (see `WirelessCommands_Hempy.h`):

| Message | Short name | Content |
|---|---|---|
| Reset | `HR` | Starts the exchange |
| Module command | `HMC1` | Time, Debug, Metric, serial log flags |
| Bucket 1, command 1 | `H1C1` | Pump speed, timeout, drain wait, disable / start / stop / tare requests |
| Bucket 1, command 2 | `H1C2` | Start weight, increment, evaporation, drain target, max weight |
| Bucket 2, command 1 | `H2C1` | Same as `H1C1` |
| Bucket 2, command 2 | `H2C2` | Same as `H1C2` |

Request flags stay set until the module confirms them. A clock received before 2020 is ignored. If no exchange completes within 65 s, the radio is re-initialized.

## Commands

Send them to `Hemp1_<command>`. Use the prefix `B1` or `B2` for the bucket, for example `Hemp1_B1On`:

| Command | Does |
|---|---|
| `On` / `Off` | Start / stop watering (stopping re-enables a disabled bucket) |
| `Dis` | Disable the bucket |
| `TareB` | Tare the weight scale (empty the platform first) |
| `TareDW` | Reset the dry and wet weight (dry = start weight, wet = max weight, measured again at the next watering) |
| `WI` | Watering increment, max 1 kg / 2.2 lbs |
| `SW` | Start weight, max 60 kg / 130 lbs |
| `MW` | Max weight, max 60 kg / 130 lbs |
| `DT` | Drain target, max 1 kg / 2.2 lbs |
| `ET` | Evaporation target, max 1 kg / 2.2 lbs |
| `PS` | Pump speed, 0-100 % |
| `T` | Pump timeout, 0-600 s |
| `D` | Drain wait time, 0-600 s |

## JSON report (every 5 s, `Hemp1_B1` and `Hemp1_B2`)

The bucket number is appended to every key (`H1` for bucket 1, `H2` for bucket 2). Example for bucket 1:

| Key | Meaning |
|---|---|
| `S` | Module online (1) / offline (0) |
| `H1` | Bucket state (table above) |
| `P1` | Pump state: 0 disabled, 1 idle, 2 running |
| `PS1` / `PT1` / `D1` | Pump speed / pump timeout / drain wait |
| `WB1` | Bucket weight |
| `DW1` / `WW1` | Dry weight / wet weight |
| `WI1` / `SW1` / `MW1` | Watering increment / start weight / max weight |
| `ET1` / `OT1` | Evaporation target / drain target |

## Troubleshooting

| Symptom | Check |
|---|---|
| Weight stays at the old value | HX711 wiring (the module keeps the last reading when the HX711 does not answer) |
| Bucket stuck in `DRY` | The pump timed out. Check the water supply, then `Hemp1_B1On` or refill the bucket |
| Pump too weak or too strong | Pump speed is mapped between the 30 % and 100 % limits |
| Module stays OFFLINE | Pipe address `Hemp1` must match the Main module, radio range |
| Wrong weights | Re-calibrate `Offset` and `Scale`, then `TareB` |
