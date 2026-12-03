# TODO: Architecture review follow-ups

Follow-up work from the architecture review of the finished restructure (2026-12-02). The restructure itself is complete; its plan was in the earlier `docs/todo.md` (see git history) and its specification is [restructure.md](restructure.md). Remaining hardware checks are GitHub issues #57 to #63 (M-1 to M-7).

**Rules**

- Same rules as the restructure: each step leaves the device working; all builds green, native tests green, Wokwi parts that cover the change green, no flash or RAM regression beyond budget.
- Any change to a `[T]` log string updates the Wokwi scenario in the same commit.
- Behaviour-changing steps are gated on their `Q-` decision (Q-18 onwards, listed at the end). Record each outcome as one line in `docs/decisions.md`.
- Per step, run only the Wokwi parts named in it (`bash test/wokwi/wokwi_test_automation.sh <part>`). Run the full suite at the end of the phase.

**Overview**

| Step | Goal | Behaviour change | Depends on |
|---|---|---|---|
| 10.1 | ADC plausibility limits the ADC can actually reach | yes (Q-18) | none |
| 10.2 | Boot-loop guard also covers crash loops after a good start | yes (Q-19) | none |
| 10.3 | Report a failed NVS init | yes (Q-20) | none |
| 10.4 | Sensing owned by the app, not the oil panel | yes (Q-21) | none |
| 10.5 | Layering check covers the firmware layers | no | 10.4 |
| 10.6 | Navigation decisions in `lib/core`, host-tested | no | none |
| 10.7 | Event-style `[T]` strings | no (log only) | 10.6 |
| 10.8 | Comments: drop restructure IDs, fix stale text | no | 10.4, 10.6 |
| 10.9 | Naming: `Settings` fields follow the standard | no | none |
| 10.10 | Native tests under ASan and UBSan | no | none |
| 10.11 | Small cleanups | no | 10.6 |
| 10.12 | CI hygiene | no | none |

---

## Phase 10: Review follow-ups

### Hardening

- [x] **10.1 Reachable ADC plausibility limits (Q-18).** Both sensors use an upper limit of 3200 mV (`oil_pressure_sensor.h`, `oil_temperature_sensor.h`), but the ESP32 ADC at 11 dB saturates around 3100 mV, so the limit is probably never exceeded. An open NTC (pin pulled to 3300 mV) then reads as a very cold, plausible temperature, and a pressure sender stuck high (5 V gives 3333 mV at the pin) pins the gauge instead of raising `SensorImplausible`.
  - [x] Decide Q-18: lower the upper limits below saturation (temperature about 3050 mV, above the −40 °C point at about 2990 mV; pressure about 3050 mV, above the 4.5 V full-scale point at 3000 mV), and/or treat a saturated raw reading (4095 counts) as implausible. The second needs `BoardIo` to expose the raw count alongside millivolts, or `AnalogChannel` to take both.
  - [x] Change `LIMITS` (and `AnalogChannel` if raw counts are used), with native tests in `test_analog_channel` for a saturated input on both channels.
  - [x] Update `docs/architecture.md` (Sensing) and the limits noted in `docs/hardware.md`.
  - [ ] Add the saturation check to the hardware issues for M-3 (#59) and M-4 (#60): an open and a stuck-high input must each raise one warning. Open: not posted (a public GitHub write; the user manages issue state). Text to add: "Saturation check: with the input open (NTC unplugged, pin pulled to 3.3 V) and with the pressure sender stuck at 5 V (3.33 V at the pin), each must raise exactly one `SensorImplausible` warning, and clear when the input returns."
- [x] **10.2 Crash-loop guard (Q-19).** `App::Begin()` resets `fatal_counter.count` as soon as start-up succeeds (`src/app/app.cpp`), so a panic or watchdog reset inside `Tick()` restarts forever, showing only the `UnexpectedReset` warning each time.
  - [x] Decide Q-19: reset the consecutive-failure count only after the device has run for a while (for example 30 s of uptime), and count a panic or watchdog reset before that point as a failed start, so the existing limit of 3 also stops crash loops on the fault screen. Pick the fault code shown (new `FaultCode`, for example `CrashLoop = 3`).
  - [x] Implement in `App` (the uptime check runs in `Tick()`). Keep the power-cycle reset of the counter. Consider resetting the RTC counter explicitly on `ESP_RST_POWERON` instead of relying on the magic value alone.
  - [x] No new `[T]` line was needed (the existing fatal line is reused). Wokwi part 8 (init failure) passes. A real crash loop is covered by `test_boot_guard` only: Wokwi has no crash injection.
  - [x] Update the Fatal state section of `docs/architecture.md`.
- [x] **10.3 Report a failed NVS init (Q-20).** `SettingsService::Begin()` reports only the erase case. When `nvs_flash_init()` fails for another reason (or the erase fails), the device runs on defaults and nothing is shown until the first save fails.
  - [x] Decide Q-20: report a `Warning` with `Fault::NvsWriteFailed` (or a new `Fault::NvsUnavailable`) when `NvsInitResult::error != ESP_OK` after `Begin()`.
  - [x] Implement, and update the reporters list in `docs/architecture.md` (Errors) if a new `Fault` is added. Native test only if a `Fault` mapping in `lib/core` changes.

### Architecture

- [x] **10.4 Move sensing out of the oil panel (Q-21).** `OemOilPanel` owns both sensors and samples them only in its own `Update()`. While Key, Lock, Error or Config is shown, nothing is sampled: no `SensorImplausible` is raised and the filter is stale on return. It also blocks a low-pressure alarm, logging or a second display, and breaks the layer table (`include/sensors/*.h` and `oem_oil_panel.h` include `hal/`).
  - [x] Decide Q-21: sensors are sampled every loop pass whatever panel is shown, so a sensor warning can now raise the error panel over Key, Lock or Config.
  - [x] Add an app-level owner (for example `src/app/oil_sensors.{h,cpp}`, `OilSensors`) built in `App` after `BoardIo`, with `Update(now)`, `ApplySettings(settings)` and a plain reading struct (`OilReadings { bool has_pressure; float pressure_bar; bool has_temperature; float temperature_c; }`) in `lib/core/types.h` or the app header.
  - [x] Move `OilPressureSensor` and `OilTemperatureSensor` to `src/app` (or `src/sensing`, listed as an app-level layer in the layer table); they keep `BoardIo` and `ErrorLog` references.
  - [x] `App::Tick()` calls `OilSensors::Update(now)` before `ScreenManager::Apply()`, so a sensor warning is seen in the same pass. `ScreenManager` hands the readings to `OemOilPanel` by value (for example `ScreenManager::Update(now, readings)` or a setter), so the panel no longer takes `BoardIo&` or `ErrorLog&`.
  - [x] The panel keeps only the gauges, the scale mapping and the dead-band; sensor calibration and sample rate settings go to `OilSensors::ApplySettings()`.
  - [x] Check the `[T] Pressure reading` and `[T] Temperature reading` lines: they now print on every panel. Update any scenario that relies on them appearing only on the oil panel. Run Wokwi parts 1, 2 and 9.
  - [x] Update the Layers diagram and table, Runtime (construction order, `Tick()` sequence) and Sensing in `docs/architecture.md`.
- [x] **10.5 Extend the layering check.** `tools/check_layering.sh` only checks `lib/core`.
  - [x] Add a second rule: `src/ui`, `src/panels`, `include/ui` and `include/panels` must not include `hal/` headers or `Arduino.h` (`DisplayDriver` stays the only LVGL user in `hal`; check that `hal` includes no `ui/` or `panels/` header).
  - [x] Confirm it fails on the current tree before 10.4 and passes after it.
  - [x] Update the layer table in `docs/architecture.md` and the check's description in `docs/standards.md`.
- [x] **10.6 Extract navigation into `lib/core` (no behaviour change).** `ScreenManager::Apply()` holds the most complex decisions in the firmware (override priority, splash deferral, error-panel tracking, restoration, re-activation of a remaining override) mixed with LVGL `Load()` calls, so only Wokwi covers them. This contradicts the functional-core principle.
  - [x] Add `lib/core/include/clarity/core/navigator.h` (`clarity::core::Navigator`): it holds `current`, `user_panel`, `splash_target`, the last acted-on `VehicleInputs`, the applied `DisplayRequest` and the key state, and has `Begin(vehicle, settings)`, `OnIntent(NavIntent)` and `Step(vehicle, errors_active, splash_finished) -> NavStep { TransitionKind kind; PanelId panel; KeyState key; ThemeId theme; }`. No LVGL, no logging.
  - [x] Native tests (`test/native/test_navigator`) for every rule the class comment of `ScreenManager` lists, at least: override priority and key present over not present; overrides deferred while the splash runs, including the pass it finishes; a short press skipping the splash (Q-08); Config modal over the user panel (Exit and restoration both return to it); key and lock changes during the error panel acted on when it is left; restoration to a still-active override; re-activation of a remaining override when another clears; boot with an override active skips the splash; at most one transition per pass and the order in which later requests replace earlier ones.
  - [x] `ScreenManager` keeps the panels, `Load()`, the swap order and the `[T]` lines, and performs the `NavStep` the navigator returns. To keep the `[T]` lines without logging in core, the step can carry the reason (for example `NavReason::KeyPresent`, `NavReason::Restore`, `NavReason::RemainingOverride`) and `ScreenManager` maps it to the existing `test_events` constants.
  - [x] No `[T]` string changes in this step. Run Wokwi parts 1, 2, 3, 5 and 7.
  - [x] Update Screens in `docs/architecture.md` and add the navigator to the Layers diagram.

### Maintainability

- [x] **10.7 Event-style `[T]` strings.** Many `[T]` lines name functions that no longer exist (`HandleShortPress() called`, `KeyPresentDeactivate() - checking for restoration`, `ErrorOccurredActivate() - Loading ERROR panel`, `CheckRestoration() called`, ...). They were kept so the old scenarios stayed valid during the restructure.
  - [x] Replace them with short event lines (for example `[T] Button: short`, `[T] Button: long`, `[T] Override: key present`, `[T] Override cleared: lock`, `[T] Restore: Oil`, `[T] Panel loaded: Key`). Drop duplicates where two lines are printed for one event (the short and long press each print two).
  - [x] Rename the constants in `include/utilities/test_events.h` to match (the current names are the old strings in capitals and some are truncated).
  - [x] Update every scenario in `test/wokwi/` in the same commit; `tools/check_test_events.py` must pass. Run the full suite.
  - [x] Update `docs/scenarios.md` and `docs/test.md` where they quote the lines.
- [x] **10.8 Comments.**
  - [x] Remove restructure item IDs (`A-`, `B-`, `C-`, `D-`, `H-`, `T-`, `X-`) and `restructure.md 2.x` section references from code comments; keep `Q-` IDs only where the reason is not obvious (`docs/standards.md` already says this). Keep the explanation the ID stood for when it matters.
  - [x] Fix stale text: "until phase 8 moves sensing out" in `oem_oil_panel.h` (done by 10.4), "8 scenario parts" and "about 9 Wokwi CI minutes" in `.github/workflows/ci.yml` (9 parts, about 11 minutes).
  - [x] Add a note at the top of `docs/restructure.md` that it is the historical specification of the completed restructure and that current behaviour is in `requirements.md`, `architecture.md` and `decisions.md`.
- [x] **10.9 `Settings` naming.** `core::Settings` and `SensorSettings` use camelCase fields (`brightnessPct`, `debounceMs`, `sampleMs`, `deadbandPct`, `showSplash`, ...), as does `SettingsLoadReport::writeFailed`, while `docs/standards.md` asks for `lowercase_with_underscores` with units in the name (`brightness_pct`).
  - [x] Rename to `brightness_pct`, `debounce_ms`, `long_press_ms`, `splash_ms`, `show_splash`, `default_panel`, `sample_ms`, `deadband_pct`, `write_failed`, and so on, across `lib/core`, `src`, the menu table and the native tests. NVS keys and namespaces do not change.
  - [x] Configure `readability-identifier-naming` in `.clang-tidy` so public struct members are checked as well, and confirm `tools/run_clang_tidy.sh` would have caught the old names.
- [x] **10.10 Sanitizers on native tests.** Add `-fsanitize=address,undefined -fno-omit-frame-pointer` to `env:native` build and link flags (check that the CI runner's toolchain supports them with Unity). Fix anything they report.
- [x] **10.11 Small cleanups.**
  - [x] Replace the function-local `static uint32_t worst_us` in `App::Tick()` with a member under `CLARITY_DEBUG`, next to `last_heap_log_ms_`.
  - [x] `ConfigPanel::selected_` duplicates the menu position `MenuNavigator` holds, and the row building (`rows_`) is untested. Move the highlighted index and the row list for each menu level into `lib/core` (`MenuNavigator` or a `SettingsMenu` helper) with native tests, so `ConfigPanel` only draws.
  - [x] `SettingsStore::Save()` rewrites every key, and `NvsStore` opens and closes a namespace for each write. Either write only the fields that differ from the last saved `Settings`, or confirm (and note in a comment) that IDF NVS skips writing an unchanged value. Add a native test with a counting `KeyValueStore` if only changed fields are written.

### CI

- [x] **10.12 CI hygiene.**
  - [x] Add `permissions: contents: read` at workflow level in `.github/workflows/ci.yml`.
  - [x] Stop the duplicate runs: limit `push` to `main` (and tags), so pull requests run once through `pull_request`.
  - [x] Move `actions/checkout`, `actions/setup-python`, `actions/cache`, `actions/upload-artifact` and `actions/download-artifact` to their current major versions that run on Node 24 (GitHub is retiring Node 20 actions). Optionally pin them by commit SHA.
  - [x] Update `.github/workflows/README.md` to match.

**Status 2026-12-02:** all steps done and verified (316 native tests under ASan and UBSan on macOS, 9 Wokwi parts, clang-tidy, cppcheck, format, layering, test events), except the one open sub-item under 10.1. The sanitizer flags were run on macOS clang only; the Linux CI runner is unconfirmed until the next CI run.

**Exit:** all of 10.1 to 10.12 done; full Wokwi suite green; native tests green under sanitizers; `docs/architecture.md` matches the code; Q-18 to Q-21 recorded in `docs/decisions.md`.

---

## Decision checklist

| Needed by | Decision |
|---|---|
| 10.1 | Q-18 ADC plausibility upper limits and saturation handling |
| 10.2 | Q-19 crash-loop guard: uptime before the failure count resets, fault code |
| 10.3 | Q-20 warning on a failed NVS init, and which `Fault` code |
| 10.4 | Q-21 sensors sampled on every panel, so a sensor warning can show over Key, Lock or Config |
