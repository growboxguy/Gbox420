# ESPHome other

These are stand-alone [ESPHome](https://esphome.io) projects. **None of them are related to the Gbox420 grow box project.**<br/>[Project Info & Setup Guide](https://growboxguy.github.io/Gbox420/esphome.html)

> `GateOpener`, `HempyStandalone`, and `SerialRelay` are stand-alone ESPHome projects. The ESPHome Main module is part of Gbox420 (`Gbox420_Mega_Main_ESPHome`) and is documented separately.

## Modules

- **[Gate Opener](https://growboxguy.github.io/Gbox420/esphome/esphome_gate.html)** (stand-alone) - Open/close a gate or garage door via a virtual button in Home Assistant
- **[Hempy Standalone](https://growboxguy.github.io/Gbox420/esphome/esphome_hempy.html)** (stand-alone) - Weight-based watering system for Hempy buckets (supports standard non-draining buckets too) with full HA dashboard integration
- **[Serial Relay](https://growboxguy.github.io/Gbox420/esphome/esphome_serialrelay.html)** (stand-alone) - Serial bridge between a Paradox alarm panel and Home Assistant using [PAI](https://github.com/ParadoxAlarmInterface/pai)

## Folder Structure

Each project has its own subfolder with a `README.md`:

### `GateOpener/` (stand-alone)
- `gate.yaml` – ESPHome config for Gate Opener (Raspberry Pi Pico W)  
- `gateESP.yaml` – ESP32 version with HTML control  
- `gateDashboard.yaml` – Home Assistant dashboard for Gate Opener  
- `secrets_gate.yaml` – Gate-specific section for your `secrets.yaml`  

### `HempyStandalone/` (stand-alone)
- `hempy.yaml` – ESPHome config for Hempy Standalone (uses external component from `components/hempy` or [GitHub](https://github.com/growboxguy/Gbox420/tree/master/ESPHome/HempyStandalone/components/hempy))  
- `hempyAutomation.yaml` – Home Assistant automation for mobile phone + HA system notifications  
- `hempyDashboard.yaml` – Home Assistant dashboard for Hempy Standalone  
- `secrets_hempy.yaml` – Hempy-specific section for your `secrets.yaml`  
- `components/hempy/` – Hempy external component (`__init__.py`, `hempy.cpp`, `hempy.h`)  

### `SerialRelay/` (stand-alone)
- `serialRelay.yaml` – ESPHome config for Serial relay between Paradox alarm panel and Home Assistant - Paradox Alarm Interface  
- `secrets_serialRelay.yaml` – Serial relay section for your `secrets.yaml`  

---

## Getting Started

**Guide:** [ESPHome Setup](https://growboxguy.github.io/Gbox420/esphome.html)

1. Verify that you have Python, Python Package Manager, and ESPHome installed<br/>
    **python --version**<br/>
    **pip --version**<br/>
    **esphome --version**<br/>
2. Copy the project subfolder (for example, `GateOpener/`) into your ESPHome config directory.
3. Customize the YAML files for your setup.
4. Append the **secrets_XXXX.yaml** file content to your own **secrets.yaml**.
5. Build and flash using the following Command Prompt commands (run them from the project subfolder, e.g. `GateOpener`)<br/>
   **esphome run gate.yaml**<br/><br/>
   The above command runs all the below commands:<br/>
    **esphome compile gate.yaml**<br/>
    **esphome upload gate.yaml**<br/>
    **esphome logs gate.yaml**       