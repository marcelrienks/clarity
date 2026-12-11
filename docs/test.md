# Testing

Four layers, from fast to slow:

| Layer | Command | What it checks | In CI |
|---|---|---|---|
| Static | `tools/check_format.sh`, `tools/check_layering.sh`, `tools/check_test_events.py`, `pio check -e release --fail-on-defect=low`, `tools/run_clang_tidy.sh` | Formatting, layering, the `[T]` contract, cppcheck, clang-tidy | `lint`, `check` |
| Host unit tests | `pio test -e native` | `lib/core` logic on the host (Unity), under ASan and UBSan | `native-test` |
| Build | `pio run -e <env>` for every firmware env | Every `#ifdef` variant compiles; size is reported per env | `build` matrix |
| Simulation | `bash test/wokwi/wokwi_test_automation.sh [part...]` | The firmware end to end in the Wokwi ESP32 simulator | `wokwi` (non-draft PRs) |

`pio` may not be on `PATH`; use `~/.platformio/penv/bin/pio`. CI jobs are described in [.github/workflows/README.md](../.github/workflows/README.md). CI pins PlatformIO 6.2.0, clang-format 23.1.5, clang-tidy 23.1.4 and Wokwi CLI v0.29.1. The `wokwi` job needs the `build` job, needs the `WOKWI_CLI_TOKEN` secret, and runs on manual runs and on non-draft pull requests from this repository only.

## Host tests (`test/native/`)

One folder per area, each with its own Unity runner: `analog_channel`, `boot_guard`, `button_fsm`, `config_menu`, `debounced_input`, `display_policy`, `error_log`, `gauge_motion`, `input_sampler`, `key_value_store`, `menu_navigator`, `navigator` (screens, modes, notifications, press routing and cancel), `notification`, `screen_set`, `settings_menu`, `settings_store`, `types`, `units`, plus a smoke test. Run one with `pio test -e native -f native/test_error_log`. They need no hardware and no LVGL. The `native` env builds them with `-Wall -Wextra -Wshadow -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined -fno-sanitize-recover=undefined`), so a memory error or undefined behaviour fails the test instead of passing silently. The doubles are `core::InMemoryKeyValueStore` (with `SetFailWrites()` and a write counter) and plain values with a time argument. Code that touches `BoardIo`, LVGL or NVS (sensors, panels, `ScreenManager`, `MenuWheel`, `NvsStore`, `DisplayDriver`, the crash-loop restart itself) is covered by Wokwi or on hardware.

## Static checks

- `check_format.sh`: clang-format must not change any tracked source under `src`, `include`, `lib` and `test` (`include/icons` and `lv_conf.h` are skipped).
- `check_layering.sh`: `lib/core` must not include platform headers (Arduino, LVGL, FreeRTOS, `esp_*`, `driver/`, `nvs`, `Preferences.h`, LovyanGFX and similar); `src/ui`, `src/panels`, `include/ui` and `include/panels` must not include `hal/` or `Arduino.h`; `src/hal` must not include `ui/` or `panels/`. Direct includes only.
- `check_test_events.py`: every `wait-serial` string in a scenario must be printable by a constant in `test_events.h`; `log_t()` may only take such a constant; no constant may go unused. `--ignore <file>` leaves a source out.
- `run_clang_tidy.sh [env...]` needs `clang-tidy` and `pio` on `PATH`. With no argument it covers `release`, `test-wokwi`, `test-wokwi-release`, `test-wokwi-splash` and `test-wokwi-failinit`, so the test-only `#ifdef` code is checked too. It builds a compile database per env (`tools/make_tidy_db.py` turns PlatformIO's into one clang can use) and fails on any finding. PlatformIO's own clang-tidy run is not used: it cannot parse the xtensa headers.
- Not tests: `tools/version.py` (PlatformIO pre-script, defines `CLARITY_VERSION` from `git describe`) and `tools/convert_icons.py` (regenerates `src/icons/*.c` from `tools/icons/*.png`).

## Wokwi scenarios

Wokwi cuts a session at 5 minutes of wall-clock time and the simulator is slow, so the scenario is split into 10 parts that each boot the firmware fresh. Each part takes 60 to 100 s; the full suite takes about 12 minutes and costs about 12 Wokwi CI minutes, so run only the part that covers a change.

| Part | File (`test/wokwi/scenario_automated_*.yaml`) | Firmware env | Covers |
|---|---|---|---|
| 1 | `1_triggers` | `test-wokwi` | Boot, first sensor readings, splash skip during the hold, theme, lock and key overrides, key recolour |
| 2 | `2_errors` | `test-wokwi` | Error panel, short press, long press (dismiss all, which also hides the active key and lock), restoration chain, theme back to Day |
| 3 | `3_theme_lights` | `test-wokwi` | Theme follows the lights signal, also inside Config; the Display section holds only Brightness |
| 4 | `4_config_sections` | `test-wokwi` | Splash skip during the fade-in; Config reached by a short press (next screen) and activated by a long press; main menu, section, option list |
| 5 | `5_config_exit` | `test-wokwi` | Splash skip during the fade-out; walk the main menu to Exit, which returns Config to view mode (`Screen: view`) |
| 6 | `6_error_release` | `test-wokwi-release` | Invalid stored setting falls back; injected error, then a short press on the only error restores (a release-only lock-up regression) and Config still opens |
| 7 | `7_splash_interrupt_splash` | `test-wokwi-splash` | Splash destroyed mid fade-in; the UI keeps running and Config opens (LVGL asserts on) |
| 8 | `8_init_failure_failinit` | `test-wokwi-failinit` | Failed init restarts twice (10 s each), the third failed start stays on the fault screen (`BootGuard`, state in RTC memory) |
| 9 | `9_deadband_save` | `test-wokwi` | Saving the dead-band setting raises no error: `Settings: applied`, and Config still answers a press |
| 10 | `10_screens` | `test-wokwi` | Screens, modes and notifications: long press on Oil flashes no actions; short press to Config, long press activates (Exit to view is part 5), short press wraps to Oil; Key dismissed by a short press and back on a line change; the Lock panel deactivates Config and Config returns in view mode; a press cancelled by a notification showing, and by the Key panel clearing under it (`Button: cancelled`) |

### Running

```bash
pio run -e test-wokwi -e test-wokwi-release -e test-wokwi-splash -e test-wokwi-failinit
export WOKWI_CLI_TOKEN=...            # from https://wokwi.com/dashboard/ci; never commit it
bash test/wokwi/wokwi_test_automation.sh        # all parts
bash test/wokwi/wokwi_test_automation.sh 6      # one part
bash test/wokwi/wokwi_test_automation.sh 3 4    # several
```

The script picks the firmware by the scenario's file suffix (`_release`, `_splash`, `_failinit` select `test-wokwi-<suffix>`; no suffix is `test-wokwi`), refuses to run if `.pio/build/<env>/firmware.bin` is missing, and runs `wokwi-cli --elf <firmware.bin> --diagram-file diagram_automated.json --scenario <file> --timeout 120000` from `test/wokwi`. Part numbers on the command line select parts. `wokwi_automated.toml` is the project file for the CLI (it points at `test-wokwi` and part 1); `wokwi.toml` and `diagram.json` are for interactive use in the Wokwi IDE or VS Code (`debug-local` firmware, DIP switch for key, lock and lights, GDB port 3333).

Install the CLI with `npm install -g @wokwi/cli` or from the [releases](https://github.com/wokwi/wokwi-cli/releases) (CI pins v0.29.1). Without a token every part fails at 0 s with `Missing WOKWI_CLI_TOKEN environment variable`, which is not a firmware failure. The script runs the parts in order and exits non-zero if any fails or times out.

### Writing or changing a scenario

- Leave at least 1000 ms after anything that rebuilds a panel or menu before the next press. 200 to 300 ms there stalled the simulator until the part timed out.
- `wait-serial` only sees output printed after its step starts. Put the wait right after the action that produces the line. A long press fires while the button is held, so wait before releasing.
- A short press during the splash skips it. A press after the splash reaches the Oil panel, which logs no skip line.
- Change a `[T]` string and its scenario in the same commit, and run `tools/check_test_events.py`.

### The `[T]` lines

Every `log_t` string, from `include/utilities/test_events.h`, with who prints it and the parts that wait for it (`%s` is a name or value). A wait matches the start of a line. `log_t` prints back-to-back repeats once, so never wait twice in a row for the same line.

| Line | Printed by | Waited for in part |
|---|---|---|
| `System ready` | `App::Begin()` | 1 to 7, 9, 10 |
| `Test: forced init failure` | `App::Begin()` with `CLARITY_TEST_FAIL_INIT` | 8 |
| `Fatal: restarting`, `Fatal: staying on the fault screen` | `App::EnterFatalState()` | 8 |
| `Settings: applied` | `App::ApplySettingsOnChange()`, on a `SettingsService` revision change | 9 |
| `Invalid stored setting replaced by default` | `SettingsService` load | 6 |
| `Test: debug errors reported` | `App::ReportDebugErrors()` (`CLARITY_DEBUG`) | none |
| `Test error injection armed` | `test_inject::Begin()` | none |
| `Test: interrupting splash mid fade-in` | `SplashPanel` (`CLARITY_TEST_SPLASH_INTERRUPT`) | 7 |
| `Error reported: WARNING`, `ERROR` or `CRITICAL` | `ReportError()` | 2, 6 (`ERROR`) |
| `Button: short`, `Button: long` | `App::Tick()` | `long`: 2 to 7, 9, 10; `short`: none |
| `Button: cancelled` | `ScreenManager::Apply()`, when the navigator cancels the press (Q-52, Q-58) | 10 |
| `Screen: next`, `Screen: active`, `Screen: view`, `Screen: no actions` | navigator events, executed by `ScreenManager` | next 3 to 7, 9, 10; active 3 to 7, 9, 10; view 5, 10; no actions 10 |
| `Override dismissed: Key` or `Lock` | navigator, short press on the notification | Key 10 |
| `Notifications: dismissed all` | navigator, long press on a notification | 2 |
| `Splash: skipped` | `SplashPanel::Skip()`, short press | 1, 4, 5, 9 |
| `Panel transition requested: <panel>` | `ScreenManager` (navigator `Request`) | 1 to 5, 9, 10 |
| `Panel loaded: <panel>` (also on an in-place reload) | `ScreenManager::Load()` | 1 to 7, 9, 10 |
| `Override: error`, `key present`, `key not present`, `lock` | navigator events | error 2; key present 1, 2, 10; key not present 1, 2; lock 1, 10 |
| `Override cleared: key present`, `key not present`, `lock` | navigator events, once no key or lock line is left | 10 |
| `Restore: override still active` | navigator, another notification was behind the one that left | none |
| `Restore: <panel>` | navigator, the last notification left: the current screen returns | 2, 6, 10 |
| `Lights: on`, `Lights: off` | navigator, on a lights line change | on 1, 3; off 2, 3 |
| `Theme applied: Day`, `Night` or `Error` | `Theme::Init()` and `Theme::Apply()` | 1, 2, 3 |
| `Key icon: green`, `Key icon: red` | `KeyPanel` when the colour is applied | green 1; red 1, 2 |
| `ConfigPanel: <row> option highlighted` (the whole row text, such as `Update Rate (ms): 500`) | `ConfigPanel`, short press | 3, 4, 5, 9 |
| `ConfigPanel: Section <title> menu loaded` | long press on a section | 3, 4, 9 |
| `ConfigPanel: Options menu for <field> loaded` | long press on a setting | 3, 4, 9 |
| `ConfigPanel: About loaded` | long press on About | none |
| `ConfigPanel: Applying <field> setting <option>` | long press on an option | 9 |
| `ConfigPanel: Returned to section <title> menu` | after a choice, or Back from an option list | 9 |
| `ConfigPanel: Executing exit function` | long press on Exit | 5 |
| `ErrorPanel: short press, <n> active`, `ErrorPanel: long press, clearing all` | navigator events (short and long press on the error notification) | short 2, 6; long 2 |
| `Sensor settings applied: pressure <unit> <ms>ms, temperature <unit> <ms>ms` | `OilSensors::ApplySettings()` (boot and every settings change) | none |
| `Pressure reading: <x.x> bar`, `Temperature reading: <n> C` | the sensors, when the displayed value changes | pressure 1, 2, 3, 6; temperature 1 |

A toggle (Show Splash) and Back from a section print no `[T]` line.

### Firmware envs

All firmware envs extend `esp32_base` (espressif32 8.0.0, board `nodemcu-32s`, Arduino, LVGL 9.3.0, LovyanGFX 1.2.7, `partitions.csv`, `-std=gnu++17`). `default_envs` are `debug-local`, `debug-upload` and `release`.

| Env | Flags (besides the base) | Purpose |
|---|---|---|
| `release` | `INVERT`, log level 0, `-Os` | The shipped build; no `[T]` lines |
| `debug-upload` | `INVERT`, `CLARITY_DEBUG`, log level 3, `-Og` | Debug build for the real device (debug error button on GPIO 34) |
| `debug-local` | `CLARITY_DEBUG`, `TEST_LOGS`, `WOKWI_EMULATOR`, log level 5, `-Og` | The scenarios with full logs, for debugging; used by `wokwi.toml` |
| `test-wokwi` | `CLARITY_DEBUG`, `TEST_LOGS`, `WOKWI_EMULATOR`, log level 0, `-Og` | Default scenario build. Only `[T]` lines on serial |
| `test-wokwi-release` | `TEST_LOGS`, `WOKWI_EMULATOR`, log level 0, `CLARITY_TEST_INJECT_ERROR`, `CLARITY_TEST_SEED_INVALID_SETTING`, `-Os` | Release-like (no `CLARITY_DEBUG`). Defects that only show without it |
| `test-wokwi-splash` | `CLARITY_DEBUG`, `TEST_LOGS`, `WOKWI_EMULATOR`, log level 0, `CLARITY_TEST_SPLASH_INTERRUPT`, `-Og` | Destroys the splash halfway through its fade-in |
| `test-wokwi-failinit` | `TEST_LOGS`, `WOKWI_EMULATOR`, log level 0, `CLARITY_TEST_FAIL_INIT`, `-Os` | `App::Begin()` always fails (F02) |
| `native` | `-Werror`, ASan, UBSan, Unity 2.6.1 | Host tests; no Arduino or LVGL |

Test-only flags: `CLARITY_TEST_FAIL_INIT` (fail in `App::Begin()` before the display starts), `CLARITY_TEST_SPLASH_INTERRUPT` (`SplashPanel` ends itself at half of its fade-in), `CLARITY_TEST_SEED_INVALID_SETTING` (`SettingsService::Begin()` stores a long press time of 1234 ms, not on the option list, before loading), `CLARITY_TEST_INJECT_ERROR`. `INVERT` is panel colour inversion for the real module. `TEST_LOGS` compiles in `log_t`.

`CLARITY_TEST_INJECT_ERROR` reports one error (source `TestInject`) on each rising edge of GPIO 34 (`test_inject.cpp`, armed with `[T] Test error injection armed`), the pin the debug error button uses; a held button is not an edge. It cannot be combined with `CLARITY_DEBUG` (a `#error` stops the build). A `CLARITY_DEBUG` build's button reports three errors per edge instead (`[T] Test: debug errors reported`). Serial input is not an option: the backlight owns GPIO 3 (UART0 RX).

### Simulated hardware (`diagram_automated.json`)

| Part | Pin | Use |
|---|---|---|
| `btn1` | GPIO 32 | Action button |
| `btn2` | GPIO 34 | Debug error trigger |
| `trigger_btn1` to `4` | GPIO 25, 26, 27, 33 | Key present, key not present, lock, lights |
| `pot1`, `pot2` | GPIO 36, 39 | Oil pressure and temperature, fixed at 330 and 660. The scenarios do not drive them |
| `r1` | GPIO 34 to GND | 10 kΩ pull-down for the debug error trigger |

The board is an ESP32 DevKit C v4. The simulator shows an ILI9341, not the real round GC9A01; the `WOKWI_EMULATOR` flag applies a mirror and BGR fix. The display backlight pin is wired to 3.3 V, not GPIO 3.

## Manual checks on hardware

Cannot run in CI: backlight and display inversion, icon appearance, flashing with the single-partition table (a full upload, including the partition table, is needed), the sender front end, and bench calibration against known inputs. These are tracked as GitHub issues #57 to #63 (M-1 to M-7).

Release smoke check on the board (#63): display, ADC readings, backlight and the real switches, after a full Wokwi suite run and a flash of `release`.

## Troubleshooting

- `pio: command not found`: use `~/.platformio/penv/bin/pio`.
- Part fails within a second or two: the token is missing or the monthly Wokwi quota is used up.
- Part times out (the script passes `--timeout 120000`, 120 s): a step waited for a line that never printed, or a press came too soon after a rebuild (see above).
- A build change under `.pio/libdeps` while VS Code PlatformIO is open can reinstall library versions; close it for a clean build.
