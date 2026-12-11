# v2.1 plan

Work items `V-nn`, in phases. Each phase leaves the firmware shippable and the Wokwi suite green.

Behaviour: [requirements.md](requirements.md). Decisions: [decisions.md](decisions.md). Design: [architecture.md](architecture.md) (V-00). Effort is a rough guess.

Item numbers were reassigned on 2026-12-08 after the second product review: Config became a screen (Q-43), one button model for every screen (Q-44), Key and Lock can be dismissed (Q-45), overrides, oil alarms and errors became one concept, notifications (Q-46), and the button model moved to phase 1 because it changes the Wokwi scenarios that every later part builds on. The review later on 2026-12-08 added Q-47 to Q-51 and item V-30 (numbered last so the other IDs stay put). The plan review of 2026-12-09 added Q-52 to Q-55 (Q-53 supersedes Q-49) and items V-31 and V-32. The notification review later on 2026-12-09 added Q-56 (supersedes Q-47) and Q-57. The docs completion of 2026-12-10 did V-31 and V-00, added Q-58 (press cancel on any change of what is shown) and Q-59 (the pod is a non-goal), and amended Q-34 (a 40 px digits size where 56 px does not fit).

## Ground rules

- Branch `v2.1`, based on `v2`. Rebase onto `v2` whenever `v2` changes (the hardware fixes from #57 to #63 land there first). Do not merge before `v2` is merged to `main`.
- Every product decision is agreed except Q-30 (sessions, deferred until after phase 6). Record agreed decisions in [../decisions.md](../decisions.md).
- Every new decision in `lib/core` gets a native test. `pio test -e native` passes under ASan and UBSan after every item.
- A new or changed `[T]` line, or a changed button flow, changes its Wokwi scenario in the same commit (CLAUDE.md).
- Per item run only the Wokwi part that covers it; the full suite at the end of a phase.
- Record `release` size after every phase in the table at the end of this file.
- Update the v2 docs ([../requirements.md](../requirements.md), [../config.md](../config.md), [../architecture.md](../architecture.md)) in the same commit as the behaviour they describe; this folder holds the design and plan, not the final reference.

## Phase 0: design

Done 2026-12-10.

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-31 | Wokwi spike, before V-00 settles the test approach: confirm in a short manual run that `set-control` on a potentiometer works with the CLI version CI pins (v0.29.1) (part 1 notes pot inputs as "not available in automation", and no part uses them yet), and that the serial session survives `esp_restart()` (part 8 suggests it does). If the pots do not work, plan a reading injection in `test_inject` for the test envs instead; parts 12, 13 and 14 depend on one or the other. **Done 2026-12-10:** pots work (`control: position`, 0 to 1); part 8 already shows the serial session continues across `esp_restart()`; no injection needed. Results in [architecture.md](architecture.md#wokwi-inputs-v-31) | — | S |
| V-00 | Revise [architecture.md](architecture.md) for the agreed decisions: screens and notifications as the two display concepts (Q-46), Config as a screen, view and active mode, the mode ring, the mount confirmation, the oil alarms, the timers; drop the return timer; Q-48, Q-50 to Q-57 (implausible values, line hold, alarm backlight floor, press cancel, notifications over every screen, the pressure alarm caveat, timer press time, error expiry by level, critical errors removed by a press); the pass order of button event and notification decision (Q-52); the Wokwi input approach from V-31. **Done 2026-12-10**, with Q-58 | V-31 | M |

## Phase 1: screens, notifications and the button model

Result: Config is the last screen, every screen has a view and an active mode, the mode ring shows it. Key, Lock and errors are notifications: short press dismisses one, long press dismisses all, held ones re-arm on a condition change. Only Oil and Config exist as screens, so the screen order is Oil, Config. Default Panel is gone. The Cluster mount is the only mount.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-01 | `screen_set.h`: `SCREEN_ORDER` (append-only, `static_assert`ed), `ScreenMask`, `Effective(mask, forced)`, `Order` with Config last, `First`, `Next`, `Count`, `HasActions(PanelId)`. `notification.h` (Q-46): sources with priority and held or latched lifetime, the shown notification, dismiss one, dismiss all, re-arm on condition change (for Key also on key state change), a fixed-size queue derived every pass from the line flags and the `ErrorLog`, the notification's theme; no source held back by a screen (Q-53); no acknowledged state (Q-57). `ErrorLog`: an entry expires by level from when it first shows (`shown_at`), not when it is reported: warning 3 s, error 5 s, critical never (Q-56); a press removes a critical entry (Q-57); a serial per entry and `Top()` (most severe, then oldest) for the notification identity (Q-58) | new `test_screen_set`: Config always last and present; wrap; skip disabled; empty mask gives Config alone; forced Oil first. New `test_notification`: priority order; errors most severe then oldest; dismissed held stays hidden until the condition clears and returns; key state change re-arms; another source still shows while one is dismissed; dismiss all clears errors and dismisses held; theme per source; every source shows over an active screen (Q-53). `test_error_log`: an unshown entry does not expire; a shown warning expires 3 s and a shown error 5 s after it first showed, also while shown; a critical never expires; a press removes a critical; serials are unique; `Top()` is most severe then oldest | M |
| V-02 | Navigator on top of both ([architecture.md](architecture.md#navigator)): shows the top notification, else the current screen; current screen and mode (view, active); the navigator routes every press with its start time (view mode, notifications, splash) and hands it to the panel only for an active screen; `NavIntent` and `Panel::OnButton()` go; Config is a screen, not a modal; `Begin` starts on the first screen; every notification deactivates an active screen (Q-53); any change of what is shown that the press did not cause cancels the press in progress (Q-52, Q-58, through V-32), including a press completing in the same pass; restoration and the error panel's line holding are no longer special cases; splash long press ignored. `[T] Screen: next`, `Screen: active`, `Screen: view`, `Screen: no actions`, `Override dismissed: %s`, `Notifications: dismissed all`; the v2 `Override: ...`, `Restore: ...` and `ErrorPanel: ...` strings kept. Wokwi parts 3, 4, 5, 6, 7 and 9 change their Config entry (short press to Config, then long press) and exit, and part 2 step 11 changes (dismiss all), in the same commit. Error, Key and Lock panel hints (requirements section 3.3 item 6). Writes Wokwi part 10 | `test_navigator`: v2 override, error, theme and splash cases keep their outcomes (some now through the notification rules); Config cases rewritten; next screen wraps; long press on Oil is `NoActions`; Key, Lock or an error over active Config returns Config in view; a press in progress when a notification shows does nothing, on the screen or on the notification; a press in progress when the shown notification clears, is replaced (error expiry, key state change) or when the splash ends does nothing (Q-58); a dismiss does not cancel the next press; dismiss one and all from Key, Lock and Error; Wokwi part 10 | L |
| V-32 | `ButtonFsm::Cancel()`: drops the press in progress, reports nothing until the button is released (Q-52); the start time of the completed press (Q-55); `App` cancels when the navigator reports a change of what is shown (Q-52, Q-58) and logs `[T] Button: cancelled` if a press was in progress or one was dropped. Needed by V-02 | `test_button_fsm`: cancel while pressed gives no short on release and no long while held; cancel after the long fired gives nothing more; cancel while idle changes nothing; the next press works; the start time is the press-down time for short and long | S |
| V-03 | `ConfigMenu`: Exit and Back from the main menu yield `Deactivate`; `ConfigPanel` draws the view card (gear icon asset, `SETTINGS`, `long: open`) and the menu when active | `test_config_menu`: Exit and Back deactivate; menu resets to row 0 on activation | M |
| V-04 | Remove Default Panel: menu row, `Settings::default_panel`, `DEFAULT_PANELS`; NVS key no longer read (left in place) | `test_settings_store`: a v2 store fixture with `default_panel = ConfigPanel` loads and the device starts on Oil; `test_settings_menu`: System rows. **Done 2026-12-11:** the test seed flag became `CLARITY_TEST_SEED_INVALID_SETTING` (long press 1234 ms), so Wokwi part 6 keeps its invalid-setting check | S |
| V-05 | `ModeRing` widget on every panel: active ring in the accent colour, 0.5 s grey flash; check against the Oil gauge arcs by eye in the Wokwi IDE, Day and Night | build all envs; Wokwi part 10 (from V-02) still passes. **Done 2026-12-11** except the by-eye check: the ring is 32 line segments, not one circle. The Wokwi test envs define `CLARITY_TEST_NO_MODE_RING` (the sim redraws Oil in seconds and parts 3 and 10 time out with the ring drawn), so the ring is not drawn there; its state and `[T] Mode ring: active / off / flash / flash ended` lines still run, and parts 5 and 10 wait for them. Draw check: `debug-local` by eye and V-29 | M |
| V-30 | Line hold (Q-50): key present, key not present and lock count as on until off for 2 s (`LINE_OFF_HOLD_MS`), after the 30 ms debounce in `InputSampler`; lights not held | `test_input_sampler`: a line blinking 0.5 s on, 0.5 s off reads steady on; off for 2 s clears; lights not held; key present to not present with present winning during the hold. Wokwi part 1 still passes (clears 2 s later; check its waits and the part's run time) | S |

Verify: `pio test -e native`; all envs build; full Wokwi suite (end of phase: parts 2 to 7 and 9 changed, part 1 slower), new part 10.

Decisions: Q-25, Q-27, Q-43, Q-44, Q-45, Q-46, Q-50, Q-52, Q-53, Q-56, Q-57, Q-58.

## Phase 2: the mount

Result: the Mount setting exists, behind a confirmation. Dash ignores the key and lock lines and has its own screen mask (Oil only exists so far, plus Config). A confirmed mount change restarts the device.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-06 | `Mount`, `Profile`, `CLUSTER_PROFILE`, `DASH_PROFILE`, `ProfileFor()`, `ApplyProfile()`; `ToString(Mount)`; the profile gives the forced screens (Cluster: Oil). The screen order skips screens that do not exist yet (an `IMPLEMENTED` mask in `screen_set.h`, widened as phases 4 to 7 add screens), so the Dash default mask can name all its screens now | new `test_profile`: masking clears key and lock for Dash only, lights untouched; forced screens per mount. `test_screen_set`: unimplemented bits are skipped | S |
| V-07 | `Settings::mount`; NVS `cfg_system/mount`; load, save, invalid value replaced by default | `test_settings_store`: missing key gives Cluster, `Dash` round-trips, unknown value rewritten | S |
| V-08 | Navigator takes the profile | `test_navigator`: every case unchanged with `CLUSTER_PROFILE`; Dash: key or lock at boot does not skip the splash, key and lock during run do nothing, errors and lights as Cluster | M |
| V-09 | Menu mount filter: rows per mount; System gains Mount; About gains `Mount:` | `test_settings_menu`, `test_config_menu`: rows per mount, a choice on a filtered menu writes the right field | M |
| V-10 | `App`: read the mount once, log `[T] Mount: %s`; on a confirmed, saved mount change log `[T] Mount change: restarting` and restart; on a failed save keep the running mount and set the in-memory mount back to it, so a later save does not store the new one (Q-23) | Wokwi part 11 | M |
| V-11 | Mount confirmation (Q-23): a `ConfigMenu` confirm state, `Cancel` first, highlighted warning block, `[T] Mount change: cancelled`; `ConfigPanel` draws it in the warning colour | `test_config_menu`: choosing the other mount opens the confirm state, the same mount does not, Cancel saves nothing, Restart writes the mount, a notification closes it without saving (`SetFailWrites()` for the failed save); after a failed mount save, a successful save of another setting does not write the mount; Wokwi part 11 | M |

Verify: native tests; all envs; Wokwi parts 1, 4, 6 and 10 (regression), new part 11.

Decisions: Q-22, Q-23, Q-24.

## Phase 3: oil alarms

Result: low oil pressure and high oil temperature take over the display in both mounts, with user-set thresholds. The device knows when the engine has run.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-12 | `EngineDetector` (Q-29); `App` logs `[T] Engine: running`, `[T] Engine: stopped` | new `test_engine`: start after 2 s at 0.3 bar and not before; no start without a valid reading; stop after 5 s under 0.2 bar; a short dip does not stop; `has_run` stays true after a stop | S |
| V-13 | `OilReadings` gains `pressure_plausible`, `temperature_plausible` from `AnalogChannel::Plausible()` (Q-48); `EngineDetector` uses them. `OilAlarm` (pure): arming (Q-38), confirmation times, margins, an invalid reading holds the state; acknowledge and re-fire are the held notification rule, not alarm state (Q-39, Q-46; V-15) | new `test_oil_alarm`: no pressure alarm before the engine has run; fires after 1 s at or below the threshold; a stall fires; clears after 2 s past the margin and not inside it; temperature fires at any time; invalid reading neither fires nor clears; an engine that never reaches 0.3 bar never arms the pressure alarm (documents the Q-54 caveat) | M |
| V-14 | Settings `Alarm Below` (`cfg_oil_pressur/alarm`), `Alarm Above` (`cfg_oil_tempera/alarm`) (Q-40); gauge danger zones and danger colours follow them; options in the selected unit (Q-33) | `test_settings_store`, `test_settings_menu`; existing gauge tests with the default thresholds unchanged | M |
| V-15 | The oil alarms as two held notification sources ahead of errors (Q-37, Q-46); `PanelId::OilAlarm`; `OilAlarmPanel` (Montserrat 24 until V-20; `--` while implausible, Q-48); `[T] Oil alarm: ...` lines; backlight at least 50 % while an alarm shows (Q-51, a pure `EffectiveBrightness` next to the theme function) | `test_notification`: alarm sources above errors, pressure over temperature, acknowledge as dismiss, re-arm after recovery; alarms deactivate an active screen. `test_navigator`: alarm over active Config and over Error, return to the current screen in view mode, Dash and Cluster alike. `test_display_policy`: brightness floor with Brightness 0 % and with an alarm; Wokwi part 12 | M |

Verify: native tests; all envs; Wokwi parts 1, 2, 6 and 10 (regression), new part 12.

Decisions: Q-29, Q-33, Q-36 to Q-40, Q-48, Q-51, Q-54.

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
| V-20 | Digits font at 56 px (Q-34); measure every format at 56 px and generate the 40 px size if any is wider than 190 px (Q-34 amended); `ValueLabel` widget; Readout and oil alarm panel final layout | build all envs; size before and after; widths recorded in the font file comment | M |
| V-21 | `PressurePanel`, `TemperaturePanel`; full-size gauge specs | Wokwi part 10 extended to load each screen once | M |
| V-22 | `WarmUpPanel`, `SessionPanel` | Wokwi part 13 loads both | M |

Verify: native tests; all envs; Wokwi parts 10, 12 and 13; then the full suite (end of phase). Check each screen by eye in the Wokwi IDE (`debug-local`) in Day and Night, with the mode ring.

Decisions: Q-32, Q-33, Q-34.

After this phase the core of v2.1 is complete: decide Q-30 (session reset).

## Phase 7: timing screens

Result: a stopwatch and a lap timer, in both mounts (Q-42).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-23 | Pure timers in `lib/core` (`stopwatch.h`, `lap_timer.h`): reset, start, stop, accumulate, lap, best, an open lap not counted; every event takes the press-down time (Q-55); `[T] Timer: reset`, `Timer: start`, `Timer: stop`, `Timer: lap` | new `test_timers`: accumulate across stop and start; reset on activation; lap and best; the open lap at stop not counted; wrap-safe `millis` arithmetic; laps with different hold times give exact differences; a stop by long press does not add the hold time | M |
| V-24 | `StopwatchPanel`; navigator routes active-mode presses to the screen with the press start time (V-32, Q-55); a notification or deactivation stops the timer | `test_navigator`: active presses go to the screen; a notification stops it and returns in view mode; Wokwi part 14 | M |
| V-25 | `LapTimerPanel` | Wokwi part 14 extended | M |

Verify: native tests; all envs; Wokwi parts 10 and 14; full suite.

Decisions: Q-42, Q-44, Q-52, Q-55.

## Phase 8: install guide

Required in v2.1. Can be written in parallel with any phase; finished before v2.1 is merged.

| ID | Item | Effort |
|---|---|---|
| V-26 | `docs/install.md` for both mounts, covering everything in [requirements.md](requirements.md#11-install-guide): parts, sender, power, Cluster install, Dash install, using the button, first power-on (mount, thresholds, units), checks before driving, the pressure alarm caveat (Q-54). The pod itself is not designed (Q-59): the guide covers fitting the board, display and button into one. Photos or diagrams under `docs/images`. Linked from the README and [../hardware.md](../hardware.md) | M, plus time at the car |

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
| `test_navigator` | changed | screens and modes, Config as a screen, press routing, notifications over screens, press cancel on any change of what is shown (Q-52, Q-58), Dash masking, timers; v2 override, error, theme and splash cases keep their outcomes except the long press on the error panel (dismiss all) |
| `test_error_log` | changed | expiry by level from first shown (Q-56); a press removes a critical (Q-57); serials, `Top()` |
| `test_input_sampler` | changed | key and lock line hold (Q-50) |
| `test_button_fsm` | changed | cancel (Q-52), press start time (Q-55) |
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
| 10 | `scenario_automated_10_screens.yaml` | `test-wokwi` | Long press on Oil: `Screen: no actions`. Short press: `Screen: next`, `Panel loaded: ConfigPanel`. Long press: `Screen: active`; Exit: `Screen: view`. Short press: back to Oil. Key line high: Key panel; short press: `Override dismissed: Key`, Oil restored; key line low then high: Key panel again. Long press on Config, then lock line: Lock panel; lock low: Config in view (`Screen: view`). Hold the button, key line high, release: `Button: cancelled`, the Key panel stays. On the Key panel: key line low, about 1 s later press and hold, wait for `Override cleared: key present` (the 2 s line hold ends during the press, inside the 1.5 s long press), release: `Button: cancelled`, no `Screen: next` (Q-58). Extended in phases 4 and 6 with the extra screens. |
| 11 | `scenario_automated_11_mount.yaml` | `test-wokwi` | Boot shows `Mount: Cluster`. Config, System, Mount, Dash: the confirmation, Cancel: `Mount change: cancelled`. Again, Restart as Dash: `Mount change: restarting`, then `Mount: Dash`. Key line high: no `Override` line. Back to Cluster through the confirmation; key line acts again. |
| 12 | `scenario_automated_12_oil_alarm.yaml` | `test-wokwi` | Starts with a short calibration of the pot positions it uses (comments record them). `Engine: running` from the default 3.5 bar, then pressure potentiometer to about 0.12 (below 0.5 bar, still plausible): `Oil alarm: pressure low`, `Panel loaded: OilAlarmPanel`. Press: `Oil alarm: acknowledged`, the screen returns in view mode. Pressure back up, then temperature above the threshold: `Oil alarm: temperature high`; temperature down: `Oil alarm: cleared`. |
| 13 | `scenario_automated_13_session.yaml` | `test-wokwi` | `Engine: running` from the pressure potentiometer. Temperature potentiometer above 80 °C: `Warm-up: reached`. Pressure to 0: `Engine: stopped`. In Dash, Warm-up and Session screens load. |
| 14 | `scenario_automated_14_timers.yaml` | `test-wokwi` | Enable Stopwatch and Lap Timer. Stopwatch: long press `Timer: reset`, short `Timer: start`, short `Timer: stop`, long `Screen: view`. Lap Timer: start, two laps (`Timer: lap`), temperature alarm during the run: `Timer: stop`, alarm panel; acknowledge: Lap Timer in view. |

Parts 11 to 14 use what V-31 found ([architecture.md](architecture.md#wokwi-inputs-v-31)): the serial session continues across `esp_restart()`, and `set-control` with `control: position` drives the potentiometers. A step waits for the alarm or engine line it expects (about 10 s, the sensor filter is slow), not for a reading value.

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The button model changes the default Cluster device | A v2 user's muscle memory (long press opens Config) no longer works; six Wokwi parts change at once | Agreed (Q-44). Change the six parts in the same commit as V-02; run the full suite at the end of phase 1. Covered in the install guide |
| Wokwi quota | Phase 1 needs a full run with six changed parts; five new parts add minutes | Run per part while working, the full suite once per phase. Check the monthly quota before phase 1 |
| Navigator rewrite in phase 1 | Regressions in key, lock, errors or the splash | Every v2 override, error, theme and splash case in `test_navigator` keeps its expected result, except the Config entry and the long press on the error panel, which change by decision |
| The default Wokwi potentiometer values trigger an oil alarm | Every part breaks, because an alarm takes over the display | Checked in V-31: the defaults read 3.5 bar and -15 °C, so no alarm. Every part logs `Engine: running` from phase 3; none waits on or against it |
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
| Mount change while a save fails | Menu and running mount disagree; a later save of another setting stores the new mount and the next boot changes mount unasked | Restart only after a successful save; on a failed save set the in-memory mount back; test with `InMemoryKeyValueStore::SetFailWrites()` |
| A press lands on something other than what it started on | An alarm acknowledged or every notification dismissed before it was seen; or a screen activated (a timer reset, the menu opened) after the notification under the press cleared | Any change of what is shown that the press did not cause cancels it (Q-52, Q-58); `test_button_fsm`, `test_navigator`, Wokwi part 10 |
| Errors now take over active screens (Q-53) | A passing sensor warning ends a lap timer run; a failed save closes the Config menu | Accepted for safety: a sender fault during a run must show |
| The engine never builds oil pressure after power-on | The pressure alarm never arms | Accepted caveat (Q-54); the danger colour still shows; the install guide says to confirm the pressure after every start |
| Simulated ADC not exactly linear | A pot position meant for a threshold misses it | Part 12 calibrates its positions first; positions with a margin from each threshold and from the implausible limits |
| Engine thresholds wrong on the real sender | Sessions start late; the pressure alarm arms late | Constants in one place; bench check in V-29 |
| 1.28 inch display too small outside the cluster | Pod unreadable | Large digits font; bench check in V-29; a larger display is a separate project (Q-32) |
| Timer accuracy | Lap times off | Each event is timed at the press-down time of its press (Q-55), so the hold time does not enter lap times; exact to a loop pass |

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
