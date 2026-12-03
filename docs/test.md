# Testing

Four layers, from fast to slow:

| Layer | Command | What it checks | In CI |
|---|---|---|---|
| Static | `tools/check_format.sh`, `tools/check_layering.sh`, `tools/check_test_events.py`, `pio check -e release`, `tools/run_clang_tidy.sh` | Formatting, layering, the `[T]` contract, cppcheck, clang-tidy | `lint`, `check` |
| Host unit tests | `pio test -e native` | `lib/core` logic on the host (Unity), under ASan and UBSan | `native-test` |
| Build | `pio run -e <env>` for every env | Every `#ifdef` variant compiles | `build` matrix |
| Simulation | `bash test/wokwi/wokwi_test_automation.sh [part...]` | The firmware end to end in the Wokwi ESP32 simulator | `wokwi` (non-draft PRs) |

`pio` may not be on `PATH`; use `~/.platformio/penv/bin/pio`. CI jobs are described in [.github/workflows/README.md](../.github/workflows/README.md).

## Host tests (`test/native/`)

One folder per area, each with its own `test_main`: `analog_channel`, `boot_guard`, `button_fsm`, `config_menu`, `debounced_input`, `display_policy`, `error_log`, `gauge_motion`, `input_sampler`, `key_value_store`, `menu_navigator`, `navigator`, `settings_menu`, `settings_store`, `types`, `units`, plus a smoke test. Run one with `pio test -e native -f native/test_error_log`. They need no hardware and no LVGL. The `native` env builds them with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined -fno-sanitize-recover=undefined`), so a memory error or undefined behaviour fails the test instead of passing silently. Code that touches `BoardIo`, LVGL or NVS (sensors, panels, `NvsStore`, the crash-loop restart itself) is covered by Wokwi or on hardware, not host tests.

## Static checks

- `check_format.sh`: clang-format must not change any project source (`include/icons` and `lv_conf.h` are skipped).
- `check_layering.sh`: `lib/core` must not include platform headers; `src/ui` and `src/panels` must not include `hal/` or `Arduino.h`; `src/hal` must not include `ui/` or `panels/`.
- `check_test_events.py`: every `wait-serial` string in a scenario must be printable by a constant in `test_events.h`; `log_t()` may only take such a constant; no constant may go unused. `--ignore <file>` leaves a source out.
- `run_clang_tidy.sh [env...]` needs `clang-tidy` on `PATH`. It builds a clang-friendly compile database per env and fails on any finding. PlatformIO's own clang-tidy run is not used: it cannot parse the xtensa headers.

## Wokwi scenarios

Wokwi cuts a session at 5 minutes of wall-clock time and the simulator is slow, so the scenario is split into 9 parts that each boot the firmware fresh. Each part takes 60 to 100 s; the full suite takes about 11 minutes and costs about 11 Wokwi CI minutes, so run only the part that covers a change.

| Part | File (`test/wokwi/scenario_automated_*.yaml`) | Firmware env | Covers |
|---|---|---|---|
| 1 | `1_triggers` | `test-wokwi` | Boot, splash skip, theme, lock and key overrides, key recolour |
| 2 | `2_errors` | `test-wokwi` | Error panel, short and long press, restoration chain, theme back to Day |
| 3 | `3_theme_lights` | `test-wokwi` | Theme follows the lights signal, also inside Config |
| 4 | `4_config_sections` | `test-wokwi` | Config main menu, section, option list |
| 5 | `5_config_exit` | `test-wokwi` | Walk the menu to Exit, return to Oil |
| 6 | `6_error_release` | `test-wokwi-release` | Error panel on the release-like build; invalid stored default panel falls back |
| 7 | `7_splash_interrupt_splash` | `test-wokwi-splash` | Splash destroyed mid-animation |
| 8 | `8_init_failure_failinit` | `test-wokwi-failinit` | Failed init restarts, boot-loop guard |
| 9 | `9_deadband_save` | `test-wokwi` | Saving the dead-band setting raises no error |

### Running

```bash
pio run -e test-wokwi -e test-wokwi-release -e test-wokwi-splash -e test-wokwi-failinit
export WOKWI_CLI_TOKEN=...            # from https://wokwi.com/dashboard/ci; never commit it
bash test/wokwi/wokwi_test_automation.sh        # all parts
bash test/wokwi/wokwi_test_automation.sh 6      # one part
bash test/wokwi/wokwi_test_automation.sh 3 4    # several
```

Install the CLI with `npm install -g @wokwi/cli` or from the [releases](https://github.com/wokwi/wokwi-cli/releases) (CI pins v0.29.1). Without a token every part fails at 0 s with `Missing WOKWI_CLI_TOKEN environment variable`, which is not a firmware failure. The script runs the parts in order and exits non-zero if any fails or times out.

### Writing or changing a scenario

- Leave at least 1000 ms after anything that rebuilds a panel or menu before the next press. 200 to 300 ms there stalled the simulator until the 5 minute cap.
- `wait-serial` only sees output printed after its step starts. Put the wait right after the action that produces the line. A long press fires while the button is held, so wait before releasing.
- A short press during the splash skips it. A press after the splash reaches the Oil panel, which logs no skip line.
- Change a `[T]` string and its scenario in the same commit, and run `tools/check_test_events.py`.

### Firmware envs

| Env | Flags | Purpose |
|---|---|---|
| `test-wokwi` | `CLARITY_DEBUG`, `TEST_LOGS`, `WOKWI_EMULATOR`, log level 0 | Default. Only `[T]` lines on serial |
| `test-wokwi-release` | `TEST_LOGS`, `WOKWI_EMULATOR`, `CLARITY_TEST_INJECT_ERROR`, `CLARITY_TEST_SEED_INVALID_PANEL` | Release-like (no `CLARITY_DEBUG`). Defects that only show without it |
| `test-wokwi-splash` | `CLARITY_DEBUG`, `CLARITY_TEST_SPLASH_INTERRUPT` | Destroys the splash halfway through its fade-in |
| `test-wokwi-failinit` | `CLARITY_TEST_FAIL_INIT` | `App::Begin()` always fails |
| `debug-local` | `CLARITY_DEBUG`, `TEST_LOGS`, `WOKWI_EMULATOR`, log level 5 | Same scenarios with full logs, for debugging |

`CLARITY_TEST_INJECT_ERROR` reports one error on each rising edge of GPIO 34 (`test_inject.cpp`), the pin the debug error button uses. It cannot be combined with `CLARITY_DEBUG`. Serial input is not an option: the backlight owns GPIO 3 (UART0 RX).

### Simulated hardware (`diagram_automated.json`)

| Part | Pin | Use |
|---|---|---|
| `btn1` | GPIO 32 | Action button |
| `btn2` | GPIO 34 | Debug error trigger |
| `trigger_btn1` to `4` | GPIO 25, 26, 27, 33 | Key present, key not present, lock, lights |
| Potentiometers | GPIO 36, 39 | Oil pressure and temperature. The scenarios do not drive them; the sensor reads mid-travel |

The simulator shows an ILI9341, not the real round GC9A01; the `WOKWI_EMULATOR` flag applies a mirror and BGR fix.

## Manual checks on hardware

Cannot run in CI: backlight and display inversion, icon appearance, flashing with the single-partition table (a full upload, including the partition table, is needed), the sender front end, and bench calibration against known inputs. These are tracked as GitHub issues #57 to #63 (M-1 to M-7).

## Troubleshooting

- `pio: command not found`: use `~/.platformio/penv/bin/pio`.
- Part fails at 0 s: the token is missing or the monthly Wokwi quota is used up.
- Part times out near 5 minutes: a step waited for a line that never printed, or a press came too soon after a rebuild (see above).
- A build change under `.pio/libdeps` while VS Code PlatformIO is open can reinstall library versions; close it for a clean build.
