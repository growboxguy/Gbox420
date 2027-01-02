# Serial Relay – Paradox Alarm Interface

ESPHome serial bridge between a Paradox alarm panel and Home Assistant, using the [Paradox Alarm Interface (PAI)](https://github.com/ParadoxAlarmInterface/pai). Exposes a UART stream over WiFi (TCP port 2323) on an ESP8266 (Wemos D1 mini Pro).

> This is a stand-alone ESPHome project and is not related to the Gbox420 grow box project.

[Guide](https://growboxguy.github.io/Gbox420/esphome/esphome_serialrelay.html)

## Files

- `serialRelay.yaml` – ESPHome configuration for the serial relay (ESP8266, uses the `oxan/esphome-stream-server` external component)
- `secrets_serialRelay.yaml` – Example `secrets.yaml` section

## Getting started

1. Copy this folder into your ESPHome config directory.
2. Customize `serialRelay.yaml` and `secrets_serialRelay.yaml` for your setup: WiFi credentials (SSID and password), UART pins, and baud rate.
3. Install ESPHome as a [Home Assistant add-on](https://esphome.io/guides/getting_started_hassio.html), or use the CLI:
   - `esphome compile serialRelay.yaml`
   - `esphome upload serialRelay.yaml`
   - `esphome logs serialRelay.yaml`
