# Hempy Standalone

Stand-alone [ESPHome](https://esphome.io) project: a weight-based watering system for Hempy buckets, running on a Raspberry Pi Pico W and connecting directly to Home Assistant (no MQTT and no Arduino Main module required).

> This is a stand-alone project and is not related to the Gbox420 grow box project.

[Guide](https://growboxguy.github.io/Gbox420/esphome/esphome_hempy.html)

## Files

- `hempy.yaml` – ESPHome configuration. Uses the external `hempy` component, downloaded from GitHub by default; to modify the watering logic locally, point `external_components` to the local `components` folder in this folder (`components/hempy`)
- `hempyAutomation.yaml` – Home Assistant automations for mobile phone + HA system notifications
- `hempyDashboard.yaml` – Home Assistant dashboard
- `secrets_hempy.yaml` – Example `secrets.yaml` section

## Getting started

1. Copy this folder into your ESPHome config directory.
2. Customize `hempy.yaml` and `secrets_hempy.yaml` for your setup: WiFi credentials (SSID and password).
3. Install ESPHome as a [Home Assistant add-on](https://esphome.io/guides/getting_started_hassio.html), or use the CLI:
   - `esphome compile hempy.yaml`
   - `esphome upload hempy.yaml` – first upload to a Pico W: copy the generated `firmware.uf2` to the Pico W while holding the BOOTSEL button; later updates can be uploaded over the air (OTA)
   - `esphome logs hempy.yaml`
