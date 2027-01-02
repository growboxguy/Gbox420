# Gate Opener

Stand-alone [ESPHome](https://esphome.io) project to open/close a gate or garage door using a virtual button in Home Assistant. It simulates a physical button press through a relay controlled by a Raspberry Pi Pico W running ESPHome.

> This is a stand-alone project and is not related to the Gbox420 grow box project.

[Guide](https://growboxguy.github.io/Gbox420/esphome/esphome_gate.html)

## Files

- `gate.yaml` – ESPHome configuration for the gate opener (Raspberry Pi Pico W)
- `gateESP.yaml` – ESP32 version with HTML control (ESP32-C3, or any ESP32 with adjustments to the output section)
- `gateDashboard.yaml` – Sample Home Assistant dashboard setup
- `secrets_gate.yaml` – Example `secrets.yaml` section. Append it to your existing `secrets.yaml`, or rename it to `secrets.yaml` and update the values

## Getting started

1. Copy this folder into your ESPHome config directory.
2. Customize `gate.yaml` (or `gateESP.yaml`) and `secrets_gate.yaml` for your setup: WiFi credentials (SSID and password) and relay pins.
3. Install ESPHome as a [Home Assistant add-on](https://esphome.io/guides/getting_started_hassio.html), or use the CLI:
   - `esphome compile gate.yaml`
   - `esphome upload gate.yaml` – first upload to a Pico W: copy the generated `firmware.uf2` to the Pico W while holding the BOOTSEL button; later updates can be uploaded over the air (OTA)
   - `esphome logs gate.yaml`
