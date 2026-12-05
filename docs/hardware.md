# Hardware Documentation

**Related Documentation:**
- **[Architecture](architecture.md)** - Software architecture
- **[Requirements](requirements.md)** - Behavioural specification

## Overview

Clarity is designed for ESP32-based automotive gauge systems with a round display. This document details the intended hardware configuration.

## Target Hardware

### Microcontroller
- **Board**: NodeMCU-32S Development Board
- **Chip**: ESP32-WROOM-32 (4MB flash; one factory app partition and NVS, no OTA)
- **Architecture**: Dual-core Tensilica Xtensa LX6
- **Clock Speed**: 240MHz
- **RAM**: 520KB SRAM (PlatformIO reports 320KB of it as usable data RAM)

### Display
- **Model**: Waveshare Round 1.28" LCD Display Module
- **Controller**: GC9A01 
- **Resolution**: 240x240 pixels
- **Shape**: Round display
- **Interface**: SPI
- **Colors**: 65K colors (RGB565)

### Display Connections (SPI)
| Function | ESP32 Pin | Wire Color |
|----------|-----------|------------|
| SCK      | GPIO 18   | Orange     |
| MOSI     | GPIO 23   | Green      |
| MISO     | -1 (NC)   | -          |
| DC       | GPIO 16   | Blue       |
| CS       | GPIO 22   | Gold       |
| RST      | GPIO 4    | Brown      |
| BL       | GPIO 3    | Gray       |
| VCC      | 3.3V      | Purple     |
| GND      | GND       | White      |

Wire colors are those of the Wokwi diagram (`test/wokwi/diagram*.json`), kept as a suggestion for the real harness.

Backlight: on the real board BL is driven from GPIO 3 by LovyanGFX `Light_PWM` (44.1 kHz, PWM channel 1, active high; `src/hal/display_driver.cpp`). The brightness setting maps 0 to 100 % onto PWM 0 to `BACKLIGHT_FULL_PWM` (100 of 255, `src/hal/board.h`). In the Wokwi simulator the ILI9341 `LED` pin is wired to 3.3 V and GPIO 3 is not connected, so the backlight is always on and the brightness setting has no visible effect there.

## Sensor Inputs

### Analog Sensors (ADC)
| Sensor           | ESP32 Pin | ADC Channel | Range    | Purpose              |
|------------------|-----------|-------------|----------|----------------------|
| Oil Pressure     | GPIO 36   | VP (ADC1_0) | 0-4095   | Engine oil pressure  |
| Oil Temperature  | GPIO 39   | VN (ADC1_3) | 0-4095   | Engine oil temperature |

All analog reads use 12 bits and 11 dB attenuation (about 0 to 3.3 V full scale; `ADC_RESOLUTION_BITS`, `ADC_ATTENUATION_DB` in `src/hal/board.h`). The sensors do not use the raw 0 to 4095 count: they read the calibrated pin voltage in millivolts (`analogReadMilliVolts`, `BoardIo::AnalogReadMilliVolts`), and the transfer constants below work in millivolts at the pin.

#### Sender: Bosch 0 261 230 482 (liquid pressure and temperature)

Datasheets: `docs/datasheets/`. The sender runs on 5 V (4.75 to 5.25 V), Bosch Trapezoid connector, mating part F 02U B00 751-01. Pins as on the sensor body (third-party mating housings are often numbered in reverse): 2 pressure signal, 3 supply +5 V, 4 ground, 5 temperature signal.

The ADC tolerates 3.3 V, so the board conditions both signals (constants in `lib/core/include/clarity/core/analog_front_end.h`):

| Signal | Circuit | At the pin |
|---|---|---|
| Pressure, GPIO 36 | Divider 10 kΩ (sender signal to pin) and 20 kΩ (pin to GND), ratio 2/3, then the RC filter | 0.5 to 4.5 V (0 to 10 bar) becomes 0.333 to 3.0 V |
| Temperature, GPIO 39 | NTC to GND, 4.7 kΩ pull-up to the 3.3 V rail, then the RC filter | 2.99 V at -40 °C, 1.14 V at 20 °C, 0.04 V at 150 °C; never above 3.3 V, even with the sender unplugged |

Notes: the pressure signal is ratiometric to the sender's 5 V supply, so a supply error shifts the reading by the same percentage. Bosch's optimum temperature pull-up is 4.6 kΩ; 4.7 kΩ is the nearest standard value and the 3.3 V supply keeps the pin in range. The firmware treats under 150 mV or over 3050 mV on pressure, and under 20 mV or over 3050 mV on temperature (the ESP32 ADC at 11 dB saturates near 3100 mV, so a higher limit could never trigger; Q-18), as a short or open sender (`SensorImplausible`). If the circuit differs from this, change only the constants in `analog_front_end.h`.

### Digital Sensors (GPIO)
| Sensor           | ESP32 Pin | Mode        | Pull Config | Purpose                    |
|------------------|-----------|-------------|-------------|----------------------------|
| Key Present      | GPIO 25   | INPUT       | PULLDOWN    | Ignition key detected      |
| Key Not Present  | GPIO 26   | INPUT       | PULLDOWN    | Ignition key not detected  |
| Lock State       | GPIO 27   | INPUT       | PULLDOWN    | Vehicle lock status        |
| Light Sensor     | GPIO 33   | INPUT       | PULLDOWN    | Vehicle (dash) lights on: selects the Night theme |
| Input Button     | GPIO 32   | INPUT       | PULLDOWN    | Single button navigation   |
| Debug Error Sensor | GPIO 34 | INPUT       | EXTERNAL*   | Debug error trigger (dev only) |

*GPIO 34 is input-only without internal pulls. Requires external pull-down resistor for stable operation in debug builds only.

**Development Only**: Debug error sensor is only active in CLARITY_DEBUG builds. This feature is completely excluded from release builds to save memory and GPIO resources.

## Power Configuration

Design intent and rough figures only. Nothing here is measured or checked by the firmware, and no datasheet in `docs/datasheets` covers it. Measure on the real board before sizing a regulator or fuse.

- **Supply Voltage**: 3.3V (regulated from 12V automotive supply; design, not built)
- **Display Current**: ~40mA (estimate, not measured; depends on backlight PWM level)
- **ESP32 Current**: ~80mA active (estimate, not measured). The firmware never enters deep sleep, so a deep-sleep current (a few µA to ~10µA in the ESP32 datasheet) does not apply.
- **Total System**: ~120mA operational (estimate, sum of the two above, not measured)

## Build Configurations

### Hardware-Specific Builds
- **debug-local**: Debug build for the simulator and local development (`CLARITY_DEBUG`, `WOKWI_EMULATOR` mirror fix, no display inversion, log level 5)
- **debug-upload**: Hardware upload build (`CLARITY_DEBUG`, so GPIO 34 is read and needs its pull-down), display inversion for Waveshare, log level 3
- **release**: Optimized production build (`-Os`) with display inversion, log level 0, no debug error input
- **test-wokwi**, **test-wokwi-release**, **test-wokwi-splash**, **test-wokwi-failinit**: simulator-only builds (`WOKWI_EMULATOR`, no inversion); see [test.md](test.md). Do not flash them to a real board.

### Conditional Compilation
```cpp
#ifdef WOKWI_EMULATOR
    // Enable horizontal mirroring for wokwi emulator limitation
    writeCommand(0x36);
    writeData(0x48);    // MX bit (0x40) + BGR bit (0x08)
#endif

#ifdef INVERT
    cfg.invert = true;  // For waveshare displays
#endif
```

## Simulator versus real board

The Wokwi diagrams (`test/wokwi/diagram.json`, `diagram_automated.json`) are a test stand, not the product wiring:

| Item | Real board | Simulator |
|---|---|---|
| Board | NodeMCU-32S | ESP32 DevKit C v4 |
| Display | GC9A01 round, 240x240 | ILI9341 square; `WOKWI_EMULATOR` sets MADCTL 0x48 (mirror + BGR) |
| Backlight | GPIO 3, PWM | `LED` wired to 3.3 V, GPIO 3 unused |
| Oil pressure, GPIO 36 | Bosch sender through the 10 kΩ / 20 kΩ divider | Potentiometer `pot1` between 3.3 V and GND, `value` 330 |
| Oil temperature, GPIO 39 | NTC with 4.7 kΩ pull-up to 3.3 V | Potentiometer `pot2` between 3.3 V and GND, `value` 660 |

The potentiometers are a plain 0 to 3.3 V source with no sender curve, so simulator readings do not follow the Bosch characteristics. Their `value` is in the Wokwi part's own units; the diagram sets no `min` or `max`, so the part's default range applies (not verified here; the pin voltage is that fraction of 3.3 V). The scenarios do not drive them.

## Hardware Assembly Notes

1. **SPI Connections**: Use short, twisted pair wires for clock/data lines
2. **Power Supply**: Ensure clean 3.3V supply with adequate current capacity
3. **ADC Inputs**: Add RC filter (10kΩ + 100nF) for sensor noise reduction
4. **Inputs**: the vehicle and button inputs use the ESP32 internal pull-down and are driven high; add a 10 kΩ external pull-down on GPIO 34
5. **Automotive Integration**: Use automotive-grade connectors and shielded cables

## Input System

### Button (GPIO 32)
* Push button to 3.3 V, internal pull-down, active high.
* Sampled by level every loop pass (no interrupt), then debounced in software: 20, 50 (default) or 100 ms, set under Config, Button.
* Short press: released after at least 50 ms and before the long-press time.
* Long press: fires once, while the button is still held, at the long-press time (1000, 1500 (default), 2000 or 3000 ms, set under Config, Button).
* There is no maximum press time.

The vehicle lines (key present, key not present, lock, lights) are debounced for 30 ms.

### Per-panel behaviour

| Panel | Short press | Long press |
|---|---|---|
| Splash | Skip the animation and load the target panel | Open Config |
| Oil, Key, Lock | No action | Open Config |
| Error | Remove the viewed error and show the next; the last one clears all and restores the previous panel | Clear all errors |
| Config | Next item | Select (enter, toggle, set, Back, Exit) |

The full menu is in [config.md](config.md).

## 12 V input conditioning

The key present, key not present, lock and lights lines come from the vehicle at about 12 V (up to 14.4 V running, with spikes and load dumps) and the ESP32 GPIOs tolerate 3.3 V only. The firmware cannot protect against this, so condition each line on the board before the GPIO:

* Level shift with a resistor divider (for example 33 kΩ in series and 10 kΩ to GND gives about 2.8 V at 12 V and about 3.35 V at 14.4 V (so the clamp is needed), above the ESP32 high threshold of about 2.5 V, which is 0.75 of the 3.3 V supply; keep the clamp below), or use an opto-isolator or transistor stage.
* Clamp the pin with a 3.3 V zener or a series resistor and a Schottky diode to the 3.3 V rail, so spikes cannot reach the pin.
* Fit an RC filter or rely on the firmware debounce (30 ms, see Input System) for contact bounce and electrical noise. Hardware filtering is still advised, because debounce does not remove spikes.
* Protect the supply input against reverse polarity and load dump (TVS diode) ahead of the 3.3 V regulator.
* Opto-isolation is the safest option when the vehicle ground is noisy or shared with high-current loads.

Verify the values against the real vehicle wiring and the measured voltages before connecting a GPIO. The firmware assumes each line reaches the pin as a clean 0 to 3.3 V level, active high.

## Pin constraints

* **GPIO 3 is the backlight (PWM).** It is also UART0 RX, so serial input to the device is not available; test input goes through GPIO 34 instead (see [test.md](test.md)).
* **GPIO 34 is input-only with no internal pull.** Fit an external pull-down (for example 10 kΩ) when a debug or test build uses it. Without one the line floats and the firmware requires 3 consecutive high samples before it counts a press. Release builds do not read it (the `test-wokwi-release` test build does, see [test.md](test.md)).
* GPIO 36 and 39 are input-only ADC1 pins.
