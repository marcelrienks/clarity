# v2.1 plan

Work items `V-nn`, in phases. Each phase leaves the firmware shippable and the Wokwi suite green.

Behaviour: [requirements.md](requirements.md). Decisions: [decisions.md](decisions.md). Design: [architecture.md](architecture.md), which predates the product reviews and is revised in V-00. Effort is a rough guess.

Item numbers were reassigned on 2026-12-08 after the second product review: Config became a screen (Q-43), one button model for every screen (Q-44), Key and Lock can be dismissed (Q-45), overrides, oil alarms and errors became one concept, notifications (Q-46), and the button model moved to phase 1 because it changes the Wokwi scenarios that every later part builds on. The review later on 2026-12-08 added Q-47 to Q-51 and item V-30 (numbered last so the other IDs stay put).

## Ground rules

- Branch `v2.1`, based on `v2`. Rebase onto `v2` whenever `v2` changes (the hardware fixes from #57 to #63 land there first). Do not merge before `v2` is merged to `main`.
- Every product decision is agreed except Q-30 (sessions, deferred until after phase 6). Record agreed decisions in [../decisions.md](../decisions.md).
- Every new decision in `lib/core` gets a native test. `pio test -e native` passes under ASan and UBSan after every item.
- A new or changed `[T]` line, or a changed button flow, changes its Wokwi scenario in the same commit (CLAUDE.md).
- Per item run only the Wokwi part that covers it; the full suite at the end of a phase.
- Record `release` size after every phase in the table at the end of this file.
- Update the v2 docs ([../requirements.md](../requirements.md), [../config.md](../config.md), [../architecture.md](../architecture.md)) in the same commit as the behaviour they describe; this folder holds the design and plan, not the final reference.

## Phase 0: design

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-00 | Revise [architecture.md](architecture.md) for the agreed decisions: screens and notifications as the two display concepts (Q-46), Config as a screen, view and active mode, the mode ring, the mount confirmation, the oil alarms, the timers; drop the return timer; Q-47 to Q-51 (warning expiry, implausible values, which notifications deactivate, line hold, alarm backlight floor) | — | M |

## Phase 1: screens, notifications and the button model

Result: Config is the last screen, every screen has a view and an active mode, the mode ring shows it. Key, Lock and errors are notifications: short press dismisses one, long press dismisses all, held ones re-arm on a condition change. Only Oil and Config exist as screens, so the screen order is Oil, Config. Default Panel is gone. The Cluster mount is the only mount.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-01 | `screen_set.h`: `SCREEN_ORDER` (append-only, `static_assert`ed), `ScreenMask`, `Effective(mask, forced)`, `Order` with Config last, `First`, `Next`, `Count`, `HasActions(PanelId)`. `notification.h` (Q-46): sources with priority and held or latched lifetime, the shown notification, dismiss one, dismiss all, re-arm on condition change (for Key also on key state change), a fixed-size queue derived every pass from the line flags and the `ErrorLog`, the notification's theme; errors held back while a screen is active (Q-49); acknowledged criticals are not active. `ErrorLog`: a warning expires 10 s after it first shows (`shown_at`), not after it is reported (Q-47) | new `test_screen_set`: Config always last and present; wrap; skip disabled; empty mask gives Config alone; forced Oil first. New `test_notification`: priority order; errors most severe then oldest; dismissed held stays hidden until the condition clears and returns; key state change re-arms; another source still shows while one is dismissed; dismiss all clears errors and dismisses held; theme per source; errors wait while a screen is active, key and lock do not. `test_error_log`: an unshown warning does not expire; a shown one expires 10 s after it first showed | M |
| V-02 | Navigator on top of both: shows the top notification, else the current screen; current screen and mode (view, active); intents `NextScreen`, `Activate`, `Deactivate`, `NoActions`, `DismissOne`, `DismissAll` replace `OpenConfig`, `ExitConfig` and `ClearErrors`; Config is a screen, not a modal; `Begin` starts on the first screen; a key or lock notification (later also an oil alarm) deactivates an active screen, an error does not (Q-49); restoration and the error panel's line holding are no longer special cases; splash long press ignored. `[T] Screen: next`, `Screen: active`, `Screen: view`, `Screen: no actions`, `Override dismissed: %s`, `Notifications: dismissed all`; the v2 `Override: ...`, `Restore: ...` and `ErrorPanel: ...` strings kept. Wokwi parts 3, 4, 5, 6, 7 and 9 change their Config entry (short press to Config, then long press) and exit, and part 2 step 11 changes (dismiss all), in the same commit. Error, Key and Lock panel hints (requirements section 3.3 item 6). Writes Wokwi part 10 | `test_navigator`: v2 override, error, theme and splash cases keep their outcomes (some now through the notification rules); Config cases rewritten; next screen wraps; long press on Oil is `NoActions`; Key or Lock over active Config returns Config in view; an error during active Config waits and shows after Exit; dismiss one and all from Key, Lock and Error; Wokwi part 10 | L |
| V-03 | `ConfigMenu`: Exit and Back from the main menu yield `Deactivate`; `ConfigPanel` draws the view card (gear icon asset, `SETTINGS`, `long: open`) and the menu when active | `test_config_menu`: Exit and Back deactivate; menu resets to row 0 on activation | M |
| V-04 | Remove Default Panel: menu row, `Settings::default_panel`, `DEFAULT_PANELS`; NVS key no longer read (left in place) | `test_settings_store`: a v2 store fixture with `default_panel = ConfigPanel` loads and the device starts on Oil; `test_settings_menu`: System rows | S |
| V-05 | `ModeRing` widget on every panel: active ring in the accent colour, 0.5 s grey flash; check against the Oil gauge arcs by eye in the Wokwi IDE, Day and Night | build all envs; Wokwi part 10 (from V-02) still passes | M |
| V-30 | Line hold (Q-50): key present, key not present and lock count as on until off for 2 s (`LINE_OFF_HOLD_MS`), after the 30 ms debounce in `InputSampler`; lights not held | `test_input_sampler`: a line blinking 0.5 s on, 0.5 s off reads steady on; off for 2 s clears; lights not held; key present to not present with present winning during the hold. Wokwi part 1 still passes (clears 2 s later; check its waits and the part's run time) | S |

Verify: `pio test -e native`; all envs build; full Wokwi suite (end of phase: parts 2 to 7 and 9 changed, part 1 slower), new part 10.

Decisions: Q-25, Q-27, Q-43, Q-44, Q-45, Q-46, Q-47, Q-49, Q-50.

## Phase 2: the mount

Result: the Mount setting exists, behind a confirmation. Dash ignores the key and lock lines and has its own screen mask (Oil only exists so far, plus Config). A confirmed mount change restarts the device.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-06 | `Mount`, `Profile`, `CLUSTER_PROFILE`, `DASH_PROFILE`, `ProfileFor()`, `ApplyProfile()`; `ToString(Mount)`; the profile gives the forced screens (Cluster: Oil). The screen order skips screens that do not exist yet (an `IMPLEMENTED` mask in `screen_set.h`, widened as phases 4 to 7 add screens), so the Dash default mask can name all its screens now | new `test_profile`: masking clears key and lock for Dash only, lights untouched; forced screens per mount. `test_screen_set`: unimplemented bits are skipped | S |
| V-07 | `Settings::mount`; NVS `cfg_system/mount`; load, save, invalid value replaced by default | `test_settings_store`: missing key gives Cluster, `Dash` round-trips, unknown value rewritten | S |
| V-08 | Navigator takes the profile | `test_navigator`: every case unchanged with `CLUSTER_PROFILE`; Dash: key or lock at boot does not skip the splash, key and lock during run do nothing, errors and lights as Cluster | M |
| V-09 | Menu mount filter: rows per mount; System gains Mount; About gains `Mount:` | `test_settings_menu`, `test_config_menu`: rows per mount, a choice on a filtered menu writes the right field | M |
| V-10 | `App`: read the mount once, log `[T] Mount: %s`; on a confirmed, saved mount change log `[T] Mount change: restarting` and restart; on a failed save keep the running mount | Wokwi part 11 | M |
| V-11 | Mount confirmation (Q-23): a `ConfigMenu` confirm state, `Cancel` first, highlighted warning block, `[T] Mount change: cancelled`; `ConfigPanel` draws it in the warning colour | `test_config_menu`: choosing the other mount opens the confirm state, the same mount does not, Cancel saves nothing, Restart writes the mount, a notification closes it without saving (`SetFailWrites()` for the failed save); Wokwi part 11 | M |

Verify: native tests; all envs; Wokwi parts 1, 4, 6 and 10 (regression), new part 11.

Decisions: Q-22, Q-23, Q-24.

## Phase 3: oil alarms

Result: low oil pressure and high oil temperature take over the display in both mounts, with user-set thresholds. The device knows when the engine has run.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-12 | `EngineDetector` (Q-29); `App` logs `[T] Engine: running`, `[T] Engine: stopped` | new `test_engine`: start after 2 s at 0.3 bar and not before; no start without a valid reading; stop after 5 s under 0.2 bar; a short dip does not stop; `has_run` stays true after a stop | S |
| V-13 | `OilReadings` gains `pressure_plausible`, `temperature_plausible` from `AnalogChannel::Plausible()` (Q-48); `EngineDetector` uses them. `OilAlarm` (pure): arming (Q-38), confirmation times, margins, acknowledge and re-fire (Q-39), an invalid reading holds the state | new `test_oil_alarm`: no pressure alarm before the engine has run; fires after 1 s at or below the threshold; a stall fires; clears after 2 s past the margin; acknowledged does not re-fire until recovered; temperature fires at any time; invalid reading neither fires nor clears | M |
| V-14 | Settings `Alarm Below` (`cfg_oil_pressur/alarm`), `Alarm Above` (`cfg_oil_tempera/alarm`) (Q-40); gauge danger zones and danger colours follow them; options in the selected unit (Q-33) | `test_settings_store`, `test_settings_menu`; existing gauge tests with the default thresholds unchanged | M |
| V-15 | The oil alarms as two held notification sources ahead of errors (Q-37, Q-46); `PanelId::OilAlarm`; `OilAlarmPanel` (Montserrat 24 until V-20; `--` while implausible, Q-48); `[T] Oil alarm: ...` lines; backlight at least 50 % while an alarm shows (Q-51, a pure `EffectiveBrightness` next to the theme function) | `test_notification`: alarm sources above errors, pressure over temperature, acknowledge as dismiss, re-arm after recovery; alarms deactivate an active screen. `test_navigator`: alarm over active Config and over Error, return to the current screen in view mode, Dash and Cluster alike. `test_display_policy`: brightness floor with Brightness 0 % and with an alarm; Wokwi part 12 | M |

Verify: native tests; all envs; Wokwi parts 1, 2, 6 and 10 (regression), new part 12.

Decisions: Q-29, Q-33, Q-36 to Q-40, Q-48, Q-51.

## Phase 4: extra screens

Result: screens can be enabled per mount. The Readout screen exists in a first, plain form (Montserrat 24).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-16 | `PanelId` gains the screens (appended); one mask per mount in settings (`cfg_screens/cluster_mask`, `cfg_screens/dash_mask`, int); Screens section with toggles (Dash: Oil too; Config never listed); Dash start on the first enabled screen or Config | `test_settings_store`, `test_settings_menu`, `test_config_menu` (Screens rows per mount), `test_navigator` (Dash with an empty mask starts on Config) | M |
| V-17 | `ScreenPanel` base (mode, ring); `OemOilPanel` derives from it; `format.h` (pressure, temperature, duration, timer time, units per Q-33); plain `ReadoutPanel` | new `test_format`: each unit, rounding, negative temperature, `--` for no value and for an implausible value (Q-48), durations over an hour, tenths, timer times across 10 minutes and one hour | M |

Verify: native tests; all envs; Wokwi part 10 extended (enable Readout, short press reaches it, lock during Readout restores to Readout).

Decisions: Q-25, Q-33.

## Phase 5: sessions

Result: run time, minimum and maximum and warm-up per session, with the provisional session rules (Q-30 deferred).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-18 | `SessionTracker`, `SessionSnapshot` on top of `EngineDetector`; snapshot to `ScreenManager::Update()` | new `test_session`: extremes only after the settle time and only from valid readings (Q-48); a new start resets; stopped values stay | M |
| V-19 | `Warm At` setting (`cfg_oil_tempera/warm_c`), options shown in the selected unit; warm-up in the tracker; `[T] Warm-up: reached` | `test_session`: warm time, start already warm gives 0, once per session; `test_settings_store`; `test_settings_menu` (options in F) | S |

Verify: native tests; Wokwi part 13.

Decisions: Q-30 (provisional), Q-31.

## Phase 6: final layouts

Result: the oil and session screens in their final layout ([screens.md](screens.md)), and the oil alarm panel with large digits.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-20 | Digits font (Q-34); `ValueLabel` widget; Readout and oil alarm panel final layout | build all envs; size before and after | M |
| V-21 | `PressurePanel`, `TemperaturePanel`; full-size gauge specs | Wokwi part 10 extended to load each screen once | M |
| V-22 | `WarmUpPanel`, `SessionPanel` | Wokwi part 13 loads both | M |

Verify: native tests; all envs; Wokwi parts 10, 12 and 13; then the full suite (end of phase). Check each screen by eye in the Wokwi IDE (`debug-local`) in Day and Night, with the mode ring.

Decisions: Q-32, Q-33, Q-34.

After this phase the core of v2.1 is complete: decide Q-30 (session reset).

## Phase 7: timing screens

Result: a stopwatch and a lap timer, in both mounts (Q-42).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-23 | Pure timers in `lib/core` (`stopwatch.h`, `lap_timer.h`): reset, start, stop, accumulate, lap, best, an open lap not counted; `[T] Timer: reset`, `Timer: start`, `Timer: stop`, `Timer: lap` | new `test_timers`: accumulate across stop and start; reset on activation; lap and best; the open lap at stop not counted; wrap-safe `millis` arithmetic | M |
| V-24 | `StopwatchPanel`; navigator routes active-mode presses to the screen; a notification or deactivation stops the timer | `test_navigator`: active presses go to the screen; a notification stops it and returns in view mode; Wokwi part 14 | M |
| V-25 | `LapTimerPanel` | Wokwi part 14 extended | M |

Verify: native tests; all envs; Wokwi parts 10 and 14; full suite.

Decisions: Q-42, Q-44.

## Phase 8: install guide

Required in v2.1. Can be written in parallel with any phase; finished before v2.1 is merged.

| ID | Item | Effort |
|---|---|---|
| V-26 | `docs/install.md` for both mounts, covering everything in [requirements.md](requirements.md#11-install-guide): parts, sender, power, Cluster install, Dash install, using the button, first power-on (mount, thresholds, units), checks before driving. Photos or diagrams under `docs/images`. Linked from the README and [../hardware.md](../hardware.md) | M, plus time at the car |

## Phase 9: night brightness

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-27 | `Night Brightness` (Q-35), `cfg_style_manag/night_pct` (the namespace that holds `brightness`), applied while the lights line is on; the alarm floor (Q-51, V-15) applies to it too | `test_settings_store`, `test_settings_menu`; Wokwi part 3 extended (lights on and off change the backlight level line, if one is logged) | S |

## Phase 10: finish

| ID | Item | Effort |
|---|---|---|
| V-28 | Update the v2 docs where earlier items did not; diagrams 06 and 07; mark v2.1 complete in [README.md](README.md) | S |
| V-29 | Full Wokwi suite; size table complete; bench checks as new GitHub issues: engine start and stop thresholds at idle and shut-down (Q-29); alarm thresholds and normal oil temperature under load (Q-40); the alarm takes over on the real board; readability of the 1.28 inch display outside the cluster in daylight and at night; Night Brightness level; the restart on a mount change; the mode ring against the gauge arcs on the real display; the blink period of the lock and key lamps against the 2 s line hold (Q-50) | S plus bench time |

## Testing

### Native suites

| Suite | New or changed | Covers |
|---|---|---|
| `test_screen_set` | new | screen order maths, Config last, forced screens |
| `test_notification` | new | sources, priority, held and latched, dismiss one and all, re-arm, theme |
| `test_profile` | new | profiles, `ApplyProfile` |
| `test_engine` | new | engine detection |
| `test_oil_alarm` | new | arming, firing, clearing, acknowledge |
| `test_session` | new | sessions, warm-up |
| `test_format` | new | numbers, units, durations, timer times |
| `test_timers` | new | stopwatch, lap timer |
| `test_navigator` | changed | screens and modes, Config as a screen, notifications over screens, Dash masking, timers; v2 override, error, theme and splash cases keep their outcomes except the long press on the error panel (dismiss all) |
| `test_error_log` | changed | warnings expire 10 s after first shown (Q-47) |
| `test_input_sampler` | changed | key and lock line hold (Q-50) |
| `test_display_policy` | changed | backlight floor during an oil alarm (Q-51) |
| `test_settings_store` | changed | new keys, masks, thresholds, Default Panel gone, defaults on a v2 store |
| `test_settings_menu`, `test_config_menu` | changed | Exit and Back deactivate, mount filter, mount confirmation, screen toggles |
| `test_types` | changed | new `PanelId` names, `ToString(Mount)` |

A "v2 store" fixture (the keys a v2 device holds, no v2.1 keys, `default_panel = ConfigPanel`) proves an updated device loads as Cluster and starts on Oil.

### Wokwi parts

Each part is about 60 to 100 s and boots fresh. Five new parts add about 6 to 8 minutes to a full run (about 17 to 19 minutes in total, from about 11). Parts 12 and 13 can be merged if the minutes matter.

Changed in phase 1 (V-02): parts 3, 4, 5, 6, 7 and 9 open Config with a short press (`Screen: next`, `Panel loaded: ConfigPanel`) then a long press (`Button: long`, `Screen: active`), and part 5's exit waits for `Screen: view` instead of `Panel loaded: OemOilPanel`. Part 2 step 11: the long press on the error panel now dismisses all notifications, so the still-active key-not-present no longer shows; the step waits for `Notifications: dismissed all` and the Oil screen instead of the Key panel (step 12 still works: activating key present is a key state change and re-arms Key). Parts 1 and 8 are unchanged.

| Part | File | Env | Covers |
|---|---|---|---|
| 10 | `scenario_automated_10_screens.yaml` | `test-wokwi` | Long press on Oil: `Screen: no actions`. Short press: `Screen: next`, `Panel loaded: ConfigPanel`. Long press: `Screen: active`; Exit: `Screen: view`. Short press: back to Oil. Key line high: Key panel; short press: `Override dismissed: Key`, Oil restored; key line low then high: Key panel again. Long press on Config, then lock line: Lock panel; lock low: Config in view (`Screen: view`). Extended in phases 4 and 6 with the extra screens. |
| 11 | `scenario_automated_11_mount.yaml` | `test-wokwi` | Boot shows `Mount: Cluster`. Config, System, Mount, Dash: the confirmation, Cancel: `Mount change: cancelled`. Again, Restart as Dash: `Mount change: restarting`, then `Mount: Dash`. Key line high: no `Override` line. Back to Cluster through the confirmation; key line acts again. |
| 12 | `scenario_automated_12_oil_alarm.yaml` | `test-wokwi` | Engine running, then pressure potentiometer to 0: `Oil alarm: pressure low`, `Panel loaded: OilAlarmPanel`. Press: `Oil alarm: acknowledged`, the screen returns in view mode. Pressure back up, then temperature above the threshold: `Oil alarm: temperature high`; temperature down: `Oil alarm: cleared`. |
| 13 | `scenario_automated_13_session.yaml` | `test-wokwi` | `Engine: running` from the pressure potentiometer. Temperature potentiometer above 80 °C: `Warm-up: reached`. Pressure to 0: `Engine: stopped`. In Dash, Warm-up and Session screens load. |
| 14 | `scenario_automated_14_timers.yaml` | `test-wokwi` | Enable Stopwatch and Lap Timer. Stopwatch: long press `Timer: reset`, short `Timer: start`, short `Timer: stop`, long `Screen: view`. Lap Timer: start, two laps (`Timer: lap`), temperature alarm during the run: `Timer: stop`, alarm panel; acknowledge: Lap Timer in view. |

Before writing parts 11, 12 and 13, confirm in a short manual run that the Wokwi ESP32 keeps the serial session across `esp_restart()` (part 8 suggests it does) and that `set-control` on a potentiometer works with the CLI version CI pins (v0.29.1).

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The button model changes the default Cluster device | A v2 user's muscle memory (long press opens Config) no longer works; six Wokwi parts change at once | Agreed (Q-44). Change the six parts in the same commit as V-02; run the full suite at the end of phase 1. Covered in the install guide |
| Wokwi quota | Phase 1 needs a full run with six changed parts; five new parts add minutes | Run per part while working, the full suite once per phase. Check the monthly quota before phase 1 |
| Navigator rewrite in phase 1 | Regressions in key, lock, errors or the splash | Every v2 override, error, theme and splash case in `test_navigator` keeps its expected result, except the Config entry and the long press on the error panel, which change by decision |
| The default Wokwi potentiometer values trigger an oil alarm | Every part breaks, because an alarm takes over the display | Check the `[T] Pressure reading` and `[T] Temperature reading` values in a part 1 log before phase 3. The pressure alarm only fires after a drop, which the existing parts never cause; the temperature must read below 100 °C |
| The mode ring clashes with the Oil gauge arcs | Ticks hidden or the ring unreadable | Checked by eye in V-05 and on the real display in V-29; adjust either radius |
| A dismissed Key or Lock warning is forgotten | The user misses a warning that is still on | It comes back on every line change or key state change; the cluster still shows its own warning lamp |
| The 2 s line hold (Q-50) slows the key and lock clears | Wokwi part 1 runs a few seconds longer; a wait with a short timeout could fail | Check part 1's waits in V-30; the hold is one constant |
| The 2 s hold is shorter than the lamp's off phase | A blinking lamp still flickers the panel and re-arms a dismiss | Bench check of the blink period (V-29); raise the constant |
| A long press meant for one notification dismisses all | Queued errors are cleared unseen (for example a long press on an oil alarm) | Accepted (Q-46). The error log is about the device; a sender fault still shows as `--` on the screens (Q-48) |
| The notification model changes v2 outcomes the tests rely on | `test_navigator` cases fail for the wrong reason | Rewrite only the cases whose outcome changes by decision (Config entry, long press on the error panel); every other v2 case keeps its expected result |
| An alarm that fires too often | The user acknowledges it by habit | Confirmation times and margins (Q-39); thresholds checked on the bench (V-29) |
| An alarm that does not fire | Engine damage | `test_oil_alarm` covers stall and loss of pressure; a bench check makes it fire on the real board |
| Menu filtering mixes table indices and row indices | A choice writes the wrong setting | `MenuRow::index` stays the table index; tests activate every row of every filtered menu |
| A stored mask bit changes meaning | Wrong screens after an update | `SCREEN_ORDER` is append-only, `static_assert`ed |
| Mount change while a save fails | Menu and running mount disagree | Restart only after a successful save; test with `InMemoryKeyValueStore::SetFailWrites()` |
| Engine thresholds wrong on the real sender | Sessions start late; the pressure alarm arms late | Constants in one place; bench check in V-29 |
| 1.28 inch display too small outside the cluster | Pod unreadable | Large digits font; bench check in V-29; a larger display is a separate project (Q-32) |
| Timer accuracy | Lap times off | Times from `millis()` at the pass the press is recognised; each lap carries the same release offset, so differences are exact to a loop pass |

## Size

| After | text | data | bss | total | Change from v2 (727,632 B) |
|---|---|---|---|---|---|
| v2 (R-10) | 463,619 | 253,020 | 10,993 | 727,632 | |
| Phase 1 | | | | | |
| Phase 2 | | | | | |
| Phase 3 | | | | | |
| Phase 4 | | | | | |
| Phase 5 | | | | | |
| Phase 6 | | | | | |
| Phase 7 | | | | | |
| Phase 9 | | | | | |
