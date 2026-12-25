# Gbox420 Demo Module

A demonstration module for the Gbox420 grow box monitoring system. This module showcases the component architecture and is useful for:

- **Third-party developers** learning the Gbox420 architecture
- **Testing** new components and features
- **Debugging** the ESPHome/Home Assistant integration
- **Learning** how to create custom modules and components

## Overview

The Demo Module consists of:

- **DemoModule_Web** - The main module that handles commands and coordinates components
- **DemoComponent_Web** - A sample component demonstrating data handling

## Features

### Sound Feedback
The demo component can play sounds through the piezo buzzer:
- On/off sounds when values change
- Test sound sequence

### Debug Logging
Enable debug mode to see detailed log messages:
- Component initialization
- Refresh ticks
- Command processing
- Value changes

### Data Type Handling
The demo component handles multiple data types:
- **Boolean** - On/Off states
- **Integer** - Whole numbers
- **Float** - Decimal values

### JSON Reporting
Reports all values in JSON format to Home Assistant:
```json
{
  "Demo1": {
    "M": "1",
    "D": "0"
  },
  "DemoComp1": {
    "B": "0",
    "I": "42",
    "F": "3.14",
    "T": "25.50",
    "U": "123"
  }
}
```

### Simulated CPU Temperature
Reports a simulated CPU temperature that varies slightly over time.

## Commands

### Module Commands (Demo1_*)
| Command | Description |
|---------|-------------|
| `Demo1_D` | Toggle debug mode |
| `Demo1_U` | Toggle metric/imperial units |
| `Demo1_R` | Report all components now |

### Component Commands (DemoComp1_*)
| Command | Data | Description |
|---------|------|-------------|
| `DemoComp1_B` | `0`/`1` or empty | Set boolean value (empty toggles) |
| `DemoComp1_I` | integer | Set integer value |
| `DemoComp1_F` | float | Set float value |
| `DemoComp1_S` | - | Play test sound |
| `DemoComp1_R` | - | Report component state |

## Home Assistant Dashboard

A dedicated **Demo** view is available in the Home Assistant dashboard with:
- Module status sensors
- Component value sensors
- Control buttons and number inputs
- History graphs

## ESPHome Integration

The demo module communicates through the existing ESPHome bridge:
1. Home Assistant sends commands via `esphome.mainesp_send_command`
2. ESPHome forwards them to the Arduino via UART
3. Arduino processes commands and reports JSON
4. ESPHome forwards JSON to Home Assistant events
5. Home Assistant template sensors parse the JSON

## File Structure

```
src/
├── Components/
│   ├── DemoComponent.h          # Base component class
│   └── DemoComponent.cpp        # Component implementation
├── Components_Web/
│   ├── DemoComponent_Web.h      # Web component with commands
│   └── DemoComponent_Web.cpp    # Web component implementation
├── Modules/
│   ├── DemoModule.h             # Base module class
│   └── DemoModule.cpp           # Module implementation
└── Modules_Web/
    ├── DemoModule_Web.h         # Web module with commands
    └── DemoModule_Web.cpp       # Web module implementation
```

## Settings

Demo settings are stored in EEPROM (see `Settings.h`):
- `DemoComponentSettings` - Component enable/disable
- `DemoModuleSettings` - Module logging options

**Note:** The settings version was incremented to 2. Send `Main1_RD` to reset to defaults if needed.

## Creating Your Own Module

To create a custom module, follow this pattern:

1. **Create the base component** in `src/Components/`
2. **Create the web component** in `src/Components_Web/`
3. **Create the base module** in `src/Modules/`
4. **Create the web module** in `src/Modules_Web/`
5. **Add settings** to `Settings.h` (and increment Version)
6. **Integrate** into `MainModule_Web`
7. **Add Home Assistant sensors** to `configuration_gbox420_main.yaml`
8. **Add dashboard cards** to `HomeAssistant_Dashboard.yaml`

## Example: Simple Component

```cpp
// MyComponent.h
class MyComponent : virtual public Common
{
public:
  MyComponent(const __FlashStringHelper *Name, Module *Parent);
  void report() override;
  void refresh_Sec() override;
};
```

```cpp
// MyComponent.cpp
MyComponent::MyComponent(const __FlashStringHelper *Name, Module *Parent)
    : Common(Name)
{
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_Sec(this);
}

void MyComponent::report()
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"V\":\"%d\"}}"),
             (PGM_P)Name, myValue);
  logToSerials(LongMessage, true, 0);
}
```

## Troubleshooting

- **No sounds**: Check that the Sound component is enabled and the buzzer is connected
- **No JSON reports**: Check that `SerialReportJSON` is enabled in settings
- **Commands not working**: Check the command format (must be `Name_Command`)
- **Sensors not updating**: Check that the JSON is being sent to Home Assistant events

## License

Part of the Gbox420 project - https://growboxguy.github.io/Gbox420/
