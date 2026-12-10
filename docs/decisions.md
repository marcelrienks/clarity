# Decisions

One line per resolved decision. Q-01 to Q-17 were raised in the restructure plan (since removed, see git history); Q-18 onwards come from the architecture review.

| ID | Decision | Date |
|---|---|---|
| Q-05 | The theme follows the dash-light signal only: lights on gives Night (red, to match the car's dash lighting), lights off gives Day, and the error panel forces Error. The saved user theme plays no part, so `EffectiveTheme(request, inputs)` is a pure function with no latch. Boot with the lights off shows Day. | 2026-11-10 |
| Q-07 | Act immediately: button actions, the debug error button and the key, lock and error overrides no longer wait for the UI to be idle (up to ~750 ms during a needle animation). They only record a transition, applied later in the same loop pass. Overrides still wait for the splash to finish (Q-06). | 2026-11-17 |
| Q-08 | A short press during the splash skips the rest of it and loads the target panel at once, as `hardware.md` documents. A long press still opens Config. | 2026-11-17 |
| Q-09 | Back from a Config option list returns one level up, to its section menu (was: the main menu). Back from a section menu still goes to the main menu. | 2026-11-19 |
| Q-10 | Remove `DiagnosticPanel` from the default panel options (`PANEL_OPTIONS`) and `PanelNames`; no such panel exists. A stored selection that is no longer an allowed option falls back to the default on load. | 2026-11-09 |
| Q-11 | Stay on `platformio/platform-espressif32` 8.0.0 (Arduino core 3.3.12, IDF 5.5.5, GCC 14.2.0). It already gives the C++20 toolchain pioarduino was meant to provide, so no switch. LVGL 9.3.0 and LovyanGFX 1.2.7 build and link on it with the flag changes below. Pin the platform exactly in 0.4. | 2026-11-05 |
| Q-12 | Keep the code's error panel behaviour: a short press removes the viewed error and the last one clears the log and restores the previous panel (a critical error is acknowledged and stays listed until cleared; in v2.1 a press removes it, Q-57). The docs that said a short press only cycles are fixed. | 2026-11-19 |
| Q-06 | Overrides (error, key, lock) wait for the splash to finish instead of interrupting it. A short press still skips the splash (Q-08). Kept today's behaviour; implemented as an explicit `Panel::Finished()` check in 4.3. | not dated |
| Q-04 | `debounce_ms` becomes contact debounce with options 20/50/100 ms (default 50). Any stored value outside those options (such as the old 200/400/600) loads as the default 50: migration 1 (Q-15) drops it, and `LoadChoice` rewrites an invalid one. | 2026-11-27 |
| Q-14 | The settings menu is a static `constexpr` descriptor table, not run-time registration. Menu-level navigation is `clarity::core::MenuNavigator`; `ConfigPanel` only draws it. | 2026-11-27 |
| Q-15 | Schema migration 1 resets the previously dead settings (offset, scale, per-sensor rate, debounce) to defaults and sets the brightness default to 100, so wiring them changes nothing on existing devices until the user edits them. | 2026-11-27 |
| Q-16 | Remove `system.update_rate`; keep its NVS key readable for migration 1 only. | 2026-11-27 |
| Q-01 | The gauge's 0–60 scale is 0.0–6.0 bar in tenths (LVGL scale values are integers, so bar × 10 gives 0.1 bar steps). Option (a): value as float bar, sender-specific `LinearTransfer`, calibration in bar. Today's 1–10 bar clamp and integer truncation go. | 2026-11-30 |
| Q-02 | Kept the linear 0–120 °C transfer at first. The sender is a Bosch 0 261 230 482; the NTC lookup table from its datasheet (deferred to 8.7) is now in place (see Q-17: `TEMPERATURE_NTC` in `bosch_0261230482.h`, built with `MakeNtcTable` in `oil_temperature_sensor.h`). | 2026-11-30 |
| Q-03 | Keep the unit settings with no numeric readout and document that they have no visible effect yet (they are kept for a future readout). No UI or schema change. Docs note lands in 9.9. | 2026-11-30 |
| Q-13 | No over-the-air update: one factory app partition plus NVS (details under "Q-13: partitions" below). | 2026-12-01 |
| Q-17 | The Bosch 0 261 230 482 is conditioned for the 3.3 V ADC as follows: pressure through a 10k/20k divider (ratio 2/3), temperature NTC pulled up with 4.7 kΩ to the 3.3 V rail. Sender curves come from the datasheets in `docs/datasheets/`: pressure 0.5 to 4.5 V = 0 to 10 bar, temperature the 20-point NTC table. The board is not built yet, so this is the design; the constants live in `analog_front_end.h`. | 2026-12-01 |
| Q-18 | Both sensors use an upper plausibility limit of 3050 mV at the pin (`PRESSURE_LIMITS`, `TEMPERATURE_LIMITS` in `analog_front_end.h`), under the ESP32 ADC saturation near 3100 mV and over the highest legitimate readings (3000 mV pressure full scale, about 2990 mV NTC at -40 °C). No raw-count check: the limit does the same job without widening `BoardIo`. Revisit if bench readings (M-3, M-4) show a 50 mV margin is too tight. | 2026-12-02 |
| Q-19 | The boot-loop guard (`core::BootGuard`) also covers crash loops: a panic or watchdog reset before 30 s of uptime counts as a failed start, and the count returns to zero only after 30 s of uptime (not at the end of `Begin()`). At 3 failed starts the device stays on the fault screen with `F03` (`FaultCode::CrashLoop`). A power-on reset clears the state explicitly. No new `[T]` line: the existing boot-loop line is printed when the device stays. Not covered by Wokwi (no crash injection); covered by `test_boot_guard`. | 2026-12-02 |
| Q-20 | A failed `nvs_flash_init()` (or a failed recovery erase) raises one `Warning` with a new `Fault::NvsUnavailable` at boot, "Storage unavailable - using default settings, changes are not saved". A separate code from `NvsWriteFailed`, which stays for a failed save. | 2026-12-02 |
| Q-21 | The oil sensors are sampled on every loop pass whatever panel is shown (`OilSensors` in `src/app`, readings handed to the oil panel by value). A sensor warning can therefore raise the error panel over Key, Lock or Config, and the `[T] Pressure reading` and `[T] Temperature reading` lines print on every panel, including during the splash (Wokwi part 1 updated). | 2026-12-02 |
| Q-22 | v2.1: the installation is chosen by one runtime setting, the mount (`Cluster` or `Dash`, where `Dash` is any install outside the cluster), plus screen toggles inside each mount. A device is installed in one place only. | 2026-12-07 |
| Q-23 | v2.1: choosing the other mount opens a confirmation view that highlights what changes, with Cancel first; on confirm the mount is saved and the device restarts at once. No restart if the save failed. | 2026-12-07 |
| Q-24 | v2.1: in the Dash mount the key and lock lines are ignored; the lights still set the theme and errors behave as v2. | 2026-12-07 |
| Q-26 | v2.1: no return-to-Oil timer. Which screen shows is the user's choice; the oil alarms (Q-36) cover safety. | 2026-12-07 |
| Q-36 | v2.1: an oil pressure override and an oil temperature override, active in both mounts, with thresholds set by the user. Priority, arming and clearing are Q-37 to Q-40. | 2026-12-07 |
| Q-25 | v2.1: screens have a fixed order and one enable bit each, one mask per mount (`SCREEN_ORDER` append-only). The screen order is the enabled screens, then Config (Q-43). Cluster: Oil always first and on, extras off by default. Dash: every screen but Config is a toggle, default Oil, Readout, Warm-up, Session; none enabled leaves Config alone. No position indicator. | 2026-12-08 |
| Q-27 | v2.1: both mounts start on the first screen of the screen order (Cluster: Oil; Dash: the first enabled screen, else Config), in view mode, behind the splash if on. Not remembered across boots. | 2026-12-08 |
| Q-28 | v2.1: the button grammar on screens is replaced by the view and active model (Q-44). | 2026-12-08 |
| Q-29 | v2.1: the engine counts as running at 0.3 bar or more for 2 s and stopped below 0.2 bar for 5 s; no valid reading blocks a start and freezes a run. Bench check later. | 2026-12-08 |
| Q-31 | v2.1: `Warm At` under Oil Temp., 60, 70, 80 or 90 °C, default 80. | 2026-12-08 |
| Q-32 | v2.1: the pod uses the same 240 x 240 GC9A01; a larger display is a later project. | 2026-12-08 |
| Q-33 | v2.1: Pressure Unit and Temperature Unit apply to every number shown and to the alarm threshold options; gauge scales stay in bar and °C; stored values stay in bar and °C. Supersedes Q-03 once it lands. | 2026-12-08 |
| Q-34 | v2.1: large digits come from a generated digits-only font, 56 px. Amended 2026-12-10: any text wider than 190 px at 56 px (V-20 measures) uses a second size of the same font at 40 px. | 2026-12-08 |
| Q-35 | v2.1: a `Night Brightness` setting, used while the lights line is on, both mounts, default 100 %. | 2026-12-08 |
| Q-37 | v2.1: display priority is oil pressure alarm, oil temperature alarm, errors, key, lock. | 2026-12-08 |
| Q-38 | v2.1: the pressure alarm arms once the engine has run since power-on, then fires after 1 s at or below the threshold. | 2026-12-08 |
| Q-39 | v2.1: an oil alarm clears by itself after 2 s past a margin (+0.2 bar, -5 °C) or is acknowledged by any press; an acknowledged alarm re-fires only after recovering and crossing again. | 2026-12-08 |
| Q-40 | v2.1: `Alarm Below` 0.3, 0.5, 0.8, 1.0, 1.5 bar (default 0.5); `Alarm Above` 90, 100, 110, 120 °C (default 100); no Off; the gauge danger zones follow them; display only, no buzzer or light output. | 2026-12-08 |
| Q-41 | v2.1: ignition power only; power from the key and lock signals is not in v2.1. | 2026-12-08 |
| Q-42 | v2.1: a Stopwatch and a Lap Timer screen. Long press in resets and waits; short presses start and stop (stopwatch) or start and mark laps (lap timer); long press out, or an override, stops all timing. Lap timer keeps current, last and best; an open lap at stop is not counted. RAM only, not linked to sessions. | 2026-12-08 |
| Q-43 | v2.1: Config is a screen, always last and always on, in both mounts. View mode shows a card; long press opens the v2 menu; Exit and Back from the main menu return to the card. The Default Panel setting is removed (NVS key no longer read). A long press during the splash no longer opens Config (changes Q-08). | 2026-12-08 |
| Q-44 | v2.1: one button model on every screen, both mounts. Short press: next screen. Long press: activates a screen with actions, otherwise a grey ring flash. An edge ring shows active mode. An override deactivates an active screen; it returns in view mode. Wokwi parts 3 to 7 and 9 change their Config entry. | 2026-12-08 |
| Q-45 | v2.1: a short press on the Key or Lock panel (Cluster) dismisses that override until its line goes off and on again or the key state changes; restoration skips dismissed overrides. Refined by Q-46. | 2026-12-08 |
| Q-46 | v2.1: two display concepts, screens (user-driven, ordered, view and active mode) and notifications (system-driven, by priority). Key, lock, the two oil alarms and every error entry are notifications: held (while a condition holds) or latched (until dismissed). The top undismissed notification shows, else the current screen. Short press dismisses the one shown, long press dismisses all (also Key and Lock behind an error: changes Wokwi part 2 step 11). Held ones re-arm only on a condition change. The shown notification sets the theme. Only the error panel shows a count. Panels stay separate classes; existing `[T]` strings kept. | 2026-12-08 |
| Q-47 | v2.1: a warning expires 10 s after it first shows, not after it is reported; a warning that has not shown does not expire; a warning on screen stays until a press. Superseded by Q-56 (2026-12-09). | 2026-12-08 |
| Q-48 | v2.1: while a sender is implausible, every number on a screen and on the oil alarm panel shows `--`; gauge needles hold the last good value (v2). Alarms, engine detection and session extremes ignore implausible values. | 2026-12-08 |
| Q-49 | v2.1: only oil alarms, key and lock deactivate an active screen. Error notifications wait while a screen is active (as for the splash) and do not expire meanwhile. Refines Q-44. Superseded by Q-53 (2026-12-09). | 2026-12-08 |
| Q-50 | v2.1: the key present, key not present and lock lines count as on until they have been off for 2 s, so a blinking lamp reads as steady and a dismiss sticks. Clearing is 2 s later than in v2. | 2026-12-08 |
| Q-51 | v2.1: while an oil alarm shows, the backlight is at least 50 %. | 2026-12-08 |
| Q-52 | v2.1: any notification that shows cancels the button press in progress (also one completing in the same pass): no short on release, no long while held. The user presses again on the notification; what the press was for on the previous screen is not done. `[T] Button: cancelled`. | 2026-12-09 |
| Q-53 | v2.1: no screen, active or not, holds a notification back. Every notification, errors included, takes over at once and deactivates an active screen (a sensor warning ends a timer run; a failed save closes Config). Only the splash still holds them back (Q-06). Supersedes Q-49. | 2026-12-09 |
| Q-54 | v2.1: accepted caveat: an engine that never reaches 0.3 bar for 2 s after power-on never arms the pressure alarm. Documented in the requirements and the install guide. | 2026-12-09 |
| Q-55 | v2.1: every timer event (start, stop, lap, stop on a deactivating long press) is timed when the button went down for that press, so the hold time does not enter lap times. Corrects Q-42's "timed on release". | 2026-12-09 |
| Q-56 | v2.1: an error notification expires by level from when it first shows, also while on screen: warning 3 s, error 5 s, critical never. An entry that has not shown does not expire. Supersedes Q-47. | 2026-12-09 |
| Q-57 | v2.1: a press removes a critical error, as any other error; there is no acknowledged state. Replaces Q-12's critical-error rule in v2.1. | 2026-12-09 |
| Q-58 | v2.1: any change of what is shown that the press in progress did not cause (a notification showing, being replaced or leaving, an error expiring, the key state changing, the splash ending) cancels that press, and drops one completing in the same pass. `[T] Button: cancelled`. Extends Q-52. | 2026-12-10 |
| Q-59 | v2.1: the Dash pod (enclosure, bezel, mount, button position) is not part of v2.1; the install guide covers fitting the device into a pod. | 2026-12-10 |

## Q-11 toolchain findings

Source: `pio run -v` on PlatformIO Core 6.2.0, 2026-11-05.

| Item | Value |
|---|---|
| Platform | `espressif32` 8.0.0, from `platformio/platform-espressif32` (not pioarduino, not the 6.x the plan assumed) |
| Arduino core | `framework-arduinoespressif32` 4.30312.261024 (Arduino core 3.3.12) |
| ESP-IDF | v5.5.5 (`IDF_VER`) |
| Libs package | `framework-arduinoespressif32-esp32-libs` 3.3.12 |
| GCC | xtensa-esp-elf 14.2.0 (crosstool-NG esp-14.2.0_20260121) |
| C++ standard, effective | `gnu++2a` (C++20). `platformio.ini` sets `-std=gnu++17`, but the core's `cpp_flags` add `-std=gnu++2b` then `-std=gnu++2a` later on the command line, so the project flag is overridden. |
| Exceptions | `-fexceptions` on, no `-fno-exceptions`. RTTI off (`-fno-rtti`). |
| `lib/core` consequences | C++20 is available: `std::span`, designated initialisers, float `std::from_chars` (GCC 14). |

## Library compatibility

The floating ranges that `platformio.ini` had at the time (before the libraries were pinned) resolved to LVGL 9.6.0, LovyanGFX 1.2.36, ArduinoJson 7.4.3 and Unity 2.6.1. With them, `release` does not build:

| LVGL | LovyanGFX | Result on this toolchain |
|---|---|---|
| 9.6.0 (floating) | 1.2.36 | Fails in `oem_oil_component.cpp`: `MAIN_DEFAULT` expands to `LV_PART_MAIN \| LV_STATE_DEFAULT`, which is `int`, passed as `lv_part_t` (`style_manager.h:15-17`). |
| 9.3.0 (pinned) | 1.2.7 (pinned) | Builds, with two flag changes below. |

Two flag changes were needed for the four envs of that time (`release`, `debug-upload`, `debug-local`, `test-wokwi`) to build on core 3.3.12:

1. Add `-D LV_KCONFIG_IGNORE`. Without it LVGL's `lv_blend_helium.S` includes `lv_conf_kconfig.h` → `esp_attr.h`, and the IDF include path is not passed to `.S` files. The project uses `lv_conf.h` through `LV_CONF_INCLUDE_SIMPLE`, so Kconfig handling is not needed.
2. Remove `-D ARDUINO_USB_MODE=1` and `-D ARDUINO_USB_CDC_ON_BOOT=1` (`release`, `debug-upload`). On a classic ESP32 they make `HardwareSerial.h` reference `HWCDCSerial`, which does not exist (`chip-debug-report.cpp`). 0.5 already lists these flags for removal.

Result with LVGL 9.3.0, LovyanGFX 1.2.7 and both changes (2026-11-06):

| Env | Build | RAM | Flash (of the 2 MB app partition of that time) |
|---|---|---|---|
| `release` | OK | 10.8% | 64.5% (1,351,723 B) |
| `debug-local` | OK | 10.9% | 69.8% (1,463,011 B) |
| `debug-upload` | OK | 10.8% | 69.6% (1,458,879 B) |
| `test-wokwi` | OK | 10.9% | 69.8% (1,463,011 B) |

These numbers are the size reference for 0.5. The app partition is now 0x3F0000 B (Q-13), so the percentages no longer apply; re-measure with `pio run -e <env> -t size`. Both flag changes are in `platformio.ini` since 0.4. `debug-local` and `test-wokwi` grew by 252 B against the first measurement (2026-11-05, 1,462,759 B), after the 0.3 log changes (restored `ConfigPanel:` messages in `config_panel.cpp`; cause not confirmed). `release` and `debug-upload` are unchanged. Re-measured 2026-11-06 in the project directory, not a clean copy.

Note: while the VS Code PlatformIO Home processes are running, they can reinstall the floating library versions into `.pio/libdeps` mid-build. Verify builds from a copy of the project, or close VS Code first.

## Q-13: partitions

No over-the-air update: nothing in `src` uses OTA and no product need was stated. `partitions.csv` is `nvs` (same offset and size as before) plus a single `factory` app partition of 0x3F0000 bytes. `otadata`, `ota_0`, `fat` (unused) and `coredump` are removed. Core dump to flash is not enabled in the prebuilt Arduino core of `espressif32` 8.0.0, so the `coredump` partition could never be written. Revisit with the toolchain decision (Q-11) if sdkconfig control is added. Decided 2026-12-01.
