# Clarity

**Embedded display manager**

Digital gauge cluster for vehicles, architected to manage any display via GPIO sensor inputs.

_Partially vibe coded with claude a learning excercise._

[![Status Badge](https://img.shields.io/badge/status-Testing-blue.svg)](https://github.com/marcelrienks/clarity)
![License Badge](https://img.shields.io/badge/license-MIT-blue)

## System Highlights

- **Functional core**: input filtering, button timing, display policy, settings and error handling are pure C++ in `lib/core`, tested on the host
- **Sampled inputs**: debounced inputs and a pure display policy decide which panel and theme to show
- **One transition point**: panels return an intent; `ScreenManager` applies at most one transition per loop pass
- **LVGL UI** for a 240x240 round display
- **Simulated end-to-end tests**: Wokwi scenarios, 9 parts, plus host unit tests and static checks in GitHub Actions
- **Panels**: oil gauges, error, configuration, key, lock and splash

## Documentation

- [Architecture](docs/architecture.md): layers, runtime, screens, sensing, settings, errors, logging
- [Behavioural specification](docs/requirements.md): what the device does
- [Usage scenarios](docs/scenarios.md): walk-throughs
- [Configuration](docs/config.md): menu, options, NVS layout
- [Hardware](docs/hardware.md): wiring, sender front end, button, pin constraints
- [Testing](docs/test.md): host tests, static checks, Wokwi scenarios
- [Coding standards](docs/standards.md)
- [Decisions](docs/decisions.md)
- [CI workflow](.github/workflows/README.md)

## Quick Start

The `pio` command may not be on `PATH`; PlatformIO's own installer puts it at `~/.platformio/penv/bin/pio`.

```bash
# Builds
pio run -e release          # hardware, optimised
pio run -e debug-upload     # hardware, debug logs and the GPIO 34 test button
pio run -e debug-local      # simulator, verbose
pio run -e test-wokwi       # simulator, automated tests

# Tests
pio test -e native                                   # host unit tests
tools/check_format.sh && tools/check_layering.sh && tools/check_test_events.py

# Wokwi scenarios: build the four test-wokwi* envs, then (needs WOKWI_CLI_TOKEN)
bash test/wokwi/wokwi_test_automation.sh        # all 9 parts
bash test/wokwi/wokwi_test_automation.sh 6      # one part
```

Flash size per env is recorded in `docs/baseline/size.md`; CI prints it for every build.

## Architecture in brief

- **Inputs** samples the key, lock, lights and button lines each loop pass, with debouncing and a short and long press state machine
- **Navigator** (`lib/core`, pure) decides the panel (errors, then key, then lock, otherwise the user panel) and the theme (lights on gives Night). **ScreenManager** owns the panels and the screen, and carries out each decision
- **Restoration**: when the overrides clear, the user panel (the default panel) returns without splash
- **Sensors**: `OilSensors` (app) samples oil pressure and temperature on every loop pass, whichever panel is shown, through an oversampled, filtered ADC channel with the sender's characteristic and a plausibility check
- **Boot guard**: failed starts and early crashes are counted in RTC memory; after 3 the device stays on a fault screen instead of restarting
- **Settings**: a typed struct stored in NVS, edited through a static menu table; `ConfigMenu` (pure) holds the menu state and `ConfigPanel` only draws it

## 🛠️ **Hardware Configuration**

### **Target Hardware**
- **Microcontroller**: NodeMCU-32S (ESP32-WROOM-32, 4MB Flash, 320KB RAM)
- **Display**: Waveshare 1.28" Round LCD (GC9A01, 240x240, SPI interface)
- **Sensors**: Bosch 0 261 230 482 oil pressure and temperature (ADC), GPIO inputs (key, lock, lights)
- **Input**: Single button navigation (GPIO 32) with short/long press detection

## 📦 **Dependencies**

### **Core Libraries**
- **[Arduino Framework](https://github.com/espressif/arduino-esp32)** - ESP32 hardware abstraction (Arduino core 3.3.12 via `espressif32` platform 8.0.0, pinned in `platformio.ini`)
- **[LVGL 9.3.0](https://docs.lvgl.io/master/)** - Advanced graphics library optimized for embedded
- **[LovyanGFX 1.2.7](https://github.com/lovyan03/LovyanGFX)** - High-performance display driver
- **[Preferences](https://github.com/espressif/arduino-esp32/tree/master/libraries/Preferences)** - ESP32 NVS storage wrapper (part of the Arduino core)

### **Development Tools**
- **[PlatformIO](https://platformio.org/)** - Cross-platform build system
- **[Wokwi](https://wokwi.com/)** - ESP32 hardware simulation platform
- **[GitHub Actions](https://github.com/features/actions)** - Lint, static analysis, host tests, builds and Wokwi scenarios

## 🏆 **Credits & Inspiration**

### **Commercial Inspiration**
- **[Rotarytronics](https://www.rotarytronics.com/)** - Professional automotive gauge products

### **Technical Foundations**
- **[Garage Tinkering](https://github.com/garagetinkering)** - ESP32 automotive applications
- **[fbiego](https://github.com/fbiego)** - LVGL implementation patterns

### **Development Contributions**
- **[Eugene Petersen](https://github.com/gino247)** - Code review and architectural feedback

## 📝 **Project Philosophy**

_**Note:** A learning project in applying testable software structure to an embedded gauge: a pure, host-tested core, a thin hardware layer, and simulated end-to-end tests. It is more structured than a simple gauge needs, on purpose._
