# Hempy module

**Arduino Nano RF: weighs two Hempy buckets and waters them when they dry out.**

Each bucket sits on a load cell. The module waters a bucket when its weight falls to the *dry weight*, waits for the runoff to drain, and only stops watering when enough water has actually drained out of the bucket. It runs on its own and exchanges data with the [Main module](../Gbox420_Mega_Main_ESPHome/README.md) over an nRF24L01+ radio.

[Assembly guide](https://growboxguy.github.io/Gbox420/hempy-bucket/hempy-module.html) | [Code documentation](https://growboxguy.github.io/Gbox420/docs/) | [Back to the project page](https://github.com/growboxguy/Gbox420)

## Data exchange reference

The complete packet and JSON reference is in the [data exchange guide](https://growboxguy.github.io/Gbox420/arduino/data-exchange.html#hempy).

The Nano does not accept serial `CMD:` or `TIME:` commands. Its local serial JSON reports are for monitoring; the Main module receives readings and command confirmations through wireless ACK payloads.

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

Board: *Arduino Nano*, ATmega328P (`arduino:avr:nano:cpu=atmega328`). Nanos with the old bootloader need *ATmega328P (Old Bootloader)*. Libraries (the optional pinned profile is in `sketch.yaml`; the build scripts use the latest):

* RF24
* ArduinoThread
* Time
* HX711

Open `Gbox420_Nano_Hempy.ino` and upload. The serial monitor (115200 baud) shows the module log. Calibrate each scale and put the `Offset` and `Scale` values into `Settings.h` (the link is in the comment next to each sensor).

### Build scripts

From the repository root, build this module with `.\build.ps1 -Sketch Gbox420_Nano_Hempy` or `./build.sh Gbox420_Nano_Hempy`. Add `-Upload` to build all selected sketches first, then select each upload port interactively; `C) Cancel all uploads` stops the remaining uploads. See the [root README](https://github.com/growboxguy/Gbox420/blob/master/README.md#build-and-upload) for CLI, library, and `arduino:avr` core setup.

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

## Settings and EEPROM

Settings are stored in the EEPROM and survive reboots. After changing the `Settings` struct increase `Version` so the stored values are replaced with the new defaults. The Main module pushes configurable bucket and pump settings at every exchange. Scale calibration and `WateringTimeLimit` remain local; wireless changes are saved to the EEPROM at the next one-minute refresh.

## Wireless protocol

The Main module sends six messages per exchange, the module answers each one in the pre-loaded ACK payload (see `WirelessCommands_Hempy.h`):

| Message | Short name | Nano ACK | Content |
|---|---|---|---|
| Reset | `HR` | `HMR1` | Starts/resets the exchange |
| Module command | `HMC1` | `HMR1` | Time, Debug, Metric, serial log flags |
| Bucket 1, command 1 | `H1C1` | `H1R1` | Pump speed, timeout, drain wait, disable / start / stop / tare requests |
| Bucket 1, command 2 | `H1C2` | `H1R2` | Start weight, increment, evaporation, drain target, max weight |
| Bucket 2, command 1 | `H2C1` | `H2R1` | Same as `H1C1` |
| Bucket 2, command 2 | `H2C2` | `H2R2` | Same as `H1C2` |

Sequence IDs are `HMC1`=0, `HMR1`=1, `H1C1`=2, `H1R1`=3, `H1C2`=4, `H1R2`=5, `H2C1`=6, `H2R1`=7, `H2C2`=8, `H2R2`=9, and `HR`=10. Packed sizes are 12/2 bytes for `HMC1`/`HMR1`, 11/20 bytes for `H1C1`/`H1R1` and `H2C1`/`H2R1`, 21/1 bytes for `H1C2`/`H1R2` and `H2C2`/`H2R2`, and 1 byte for `HR`.

Request flags stay set until the module confirms them. A clock received before 2026-04-20 is ignored. If no exchange completes within 60 s, the radio is re-initialized.

## Commands

Send them to `Hemp1_<command>`. Use the prefix `B1` or `B2` for the bucket, for example `Hemp1_B1On`. These commands are handled by the Main module and forwarded to the Nano. The weight limits below are the Main module's limits, selected by its Metric setting. The Nano's local `Settings.h` constants are different (`100/220` for full weights and `10/22` for small weights); they are not applied to the forwarded values. Weight numbers are not automatically converted between kg and lbs.

| Command | Does |
|---|---|
| `On` / `Off` | Start / stop watering (stopping re-enables a disabled bucket) |
| `Dis` | Disable the bucket |
| `TareB` | Tare the weight scale (empty the platform first) |
| `TareDW` | Reset the dry and wet weight (dry = start weight, wet = max weight, measured again at the next watering) |
| `WI` | Watering increment, Main limit 1 in metric mode / 2.2 in imperial mode (scale units) |
| `SW` | Start weight, Main limit 60 in metric mode / 130 in imperial mode (scale units) |
| `MW` | Max weight, Main limit 60 in metric mode / 130 in imperial mode (scale units) |
| `DT` | Drain target, Main limit 1 in metric mode / 2.2 in imperial mode (scale units) |
| `ET` | Evaporation target, Main limit 1 in metric mode / 2.2 in imperial mode (scale units) |
| `PS` | Pump speed, 0-100 % |
| `T` | Pump timeout, 0-600 s |
| `D` | Drain wait time, 0-600 s |

## JSON reports (every 5 s)

### Nano local serial reports

The Nano prints one JSON object per component to its local serial monitor. These reports are for monitoring; the Main module receives the corresponding data wirelessly.

| Report | Fields |
|---|---|
| `Sound1` | `S` sound enabled |
| `WeightB1`, `WeightB2` | `W` bucket weight |
| `Pump1`, `Pump2` | `S` pump state, `T` pump timeout |
| `Bucket1`, `Bucket2` | `S` bucket state, `D` dry weight, `W` wet weight, `M` max weight, `WI` watering increment, `ET` evaporation target, `DT` drain target, `DW` drain wait |

### Main module wireless-proxy reports

The Main module prints `Hemp1_B1` and `Hemp1_B2`. The bucket number is appended to every key (`H1` for bucket 1, `H2` for bucket 2). Example for bucket 1:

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
