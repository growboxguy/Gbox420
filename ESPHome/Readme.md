# Gbox420 - ESPHome Edition

Welcome to the **ESPHome version** of the Gbox420 project.  
This is a full rewrite of the original C implementation, designed to run on a Raspberry Pi Pico W (or ESP8266/ESP32) using the [ESPHome](https://esphome.io) platform.<br/>[Project Info & Setup Guide](https://growboxguy.github.io/Gbox420/esphome.html)

> **Stand-alone projects:** `GateOpener`, `HempyStandalone`, and `SerialRelay` are stand-alone ESPHome projects and are not related to the Gbox420 grow box project.

## Modules

- **[Gate Opener](https://growboxguy.github.io/Gbox420/esphome/esphome_gate.html)** (stand-alone) - Open/close a gate or garage door via a virtual button in Home Assistant
- **[Hempy Standalone](https://growboxguy.github.io/Gbox420/esphome/esphome_hempy.html)** (stand-alone) - Weight-based watering system for Hempy buckets (supports standard non-draining buckets too) with full HA dashboard integration
- **[Serial Relay](https://growboxguy.github.io/Gbox420/esphome/esphome_serialrelay.html)** (stand-alone) - Serial bridge between a Paradox alarm panel and Home Assistant using [PAI](https://github.com/ParadoxAlarmInterface/pai)

### In Progress / Planned:
- **Main:** Monitor and control AC power (lights, fans, DC adapters)
- **Aeroponics:** Manage an aeroponics tote (solenoids, pump, pressure sensor, temp sensor)
- **Reservoir:** Monitor reservoir weight, pH, TDS, and auto-dosing nutrients
## Folder Structure

Each project has its own subfolder with a `README.md`:

### `GateOpener/` (stand-alone)
- `gate.yaml` – ESPHome config for Gate Opener (Raspberry Pi Pico W)  
- `gateESP.yaml` – ESP32 version with HTML control  
- `gateDashboard.yaml` – Home Assistant dashboard for Gate Opener  
- `secrets_gate.yaml` – Gate-specific section for your `secrets.yaml`  

### `HempyStandalone/` (stand-alone)
- `hempy.yaml` – ESPHome config for Hempy Standalone (uses external component from `components/hempy` or [GitHub](https://github.com/growboxguy/Gbox420/tree/master/ESPHome/components/hempy))  
- `hempyAutomation.yaml` – Home Assistant automation for mobile phone + HA system notifications  
- `hempyDashboard.yaml` – Home Assistant dashboard for Hempy Standalone  
- `secrets_hempy.yaml` – Hempy-specific section for your `secrets.yaml`  

### `SerialRelay/` (stand-alone)
- `serialRelay.yaml` – ESPHome config for Serial relay between Paradox alarm panel and Home Assistant - Paradox Alarm Interface  
- `secrets_serialRelay.yaml` – Serial relay section for your `secrets.yaml`  

### `components/hempy/`
- `components/hempy/__init__.py` – Maps ESPHome YAML config to C++ logic  
- `components/hempy/hempy.cpp` – Watering logic (C++)  
- `components/hempy/hempy.h` – Header file  

---

## Getting Started 

**Guide:** [ESPHome Setup](https://growboxguy.github.io/Gbox420/esphome/esphome_hempy.html#h.h3ovvputqo8q)

0. Verify you have Python, Python Package Manager and ESPHome installed<br/>
    **python --versio**<br/>
    **pip --version**<br/>
    **esphome --version**<br/>
1. Copy this folder into your ESPHome config directory
2. Customize the YAML files for your setup
3. Append **secrets_XXXX.yaml** file content to your own **secrets.yaml**
4. Build and flash using the following Command Prompt commands (run them from the project subfolder, e.g. `GateOpener`)<br/>
   **esphome run gate.yaml**<br/><br/>
   The above command runs all the below commands:<br/>
    **esphome compile gate.yaml**<br/>
    **esphome upload gate.yaml**<br/>
    **esphome logs gate.yaml**       