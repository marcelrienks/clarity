# Logging, test contract and build environments

```mermaid
flowchart LR
  EV["include/utilities/test_events.h<br/>inline constexpr char formats"]
  LT["log_t(format, args)<br/>only exists with TEST_LOGS<br/>256 byte buffer, repeat suppression:<br/>every 25th repeat printed, total on change"]
  SER["Serial: [T] message"]
  WOK["Wokwi scenario YAML<br/>wait-serial strings"]
  CHK["tools/check_test_events.py (CI lint)"]
  EV --> LT --> SER --> WOK
  CHK -. "scenario waits for a string no constant can print" .-> EV
  CHK -. "log_t given a literal or unknown constant" .-> LT
  CHK -. "constant unused" .-> EV
```

The `[T]` lines are an interface. Change a string and its scenario in the same commit. A line repeated back to back is suppressed, so a scenario must not wait for the same line twice in a row without something else printed between.

```mermaid
flowchart TD
  subgraph envs["PlatformIO environments (esp32_base: espressif32 8.0.0, LVGL 9.3.0, LovyanGFX 1.2.7)"]
    direction LR
    rel["release<br/>INVERT, no TEST_LOGS"]
    dbu["debug-upload<br/>INVERT, CLARITY_DEBUG"]
    dbl["debug-local<br/>CORE_DEBUG_LEVEL 5 + TEST_LOGS"]
    tw["test-wokwi<br/>CLARITY_DEBUG, TEST_LOGS, WOKWI_EMULATOR"]
    twr["test-wokwi-release<br/>no CLARITY_DEBUG, TEST_INJECT_ERROR,<br/>SEED_INVALID_PANEL, -Os"]
    tws["test-wokwi-splash<br/>debug + SPLASH_INTERRUPT"]
    twf["test-wokwi-failinit<br/>TEST_FAIL_INIT"]
    nat["native: host unit tests of lib/core"]
  end
  subgraph parts["Wokwi scenario parts (each under the 5 min free-plan cap)"]
    direction LR
    p1["1 triggers"]
    p2["2 errors and restoration"]
    p3["3 theme follows lights"]
    p4["4 config sections"]
    p5["5 config exit"]
    p6["6 error panel, release-like"]
    p7["7 splash interrupt"]
    p8["8 init failure"]
    p9["9 dead-band save"]
  end
  tw --> p1
  tw --> p2
  tw --> p3
  tw --> p4
  tw --> p5
  tw --> p9
  twr --> p6
  tws --> p7
  twf --> p8
```

Part-to-environment mapping follows the scenario file names (`_release`, `_splash`, `_failinit` suffixes); parts 1 to 5 and 9 use the base `test-wokwi` firmware. `CLARITY_TEST_INJECT_ERROR` and `CLARITY_DEBUG` both claim GPIO 34, so a build with both fails with `#error`.

```mermaid
flowchart LR
  T1["native tests (17 suites)<br/>analog_channel, boot_guard, button_fsm, config_menu,<br/>debounced_input, display_policy, error_log, gauge_motion,<br/>input_sampler, key_value_store, menu_navigator, navigator,<br/>settings_menu, settings_store, smoke, types, units"]
  C["lib/core<br/>compiled for firmware and native"]
  W["Wokwi scenarios<br/>whole firmware on emulated ESP32"]
  F["Firmware shell<br/>hal, ui, panels, app"]
  T1 --> C
  W --> F
  W --> C
```

The split follows the architecture: everything with a decision in it is in `lib/core` and tested on the host in milliseconds. Wokwi covers the shell (LVGL, GPIO, NVS, timing) and the wiring between the two.
