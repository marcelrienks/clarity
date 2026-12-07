# v2.1 plan

Work items `V-nn`, in phases. Each phase leaves the firmware shippable: the Cluster mount with default settings behaves as v2 (plus the oil alarms from phase 2) after every phase, and the 9 v2 Wokwi parts keep passing.

Behaviour: [requirements.md](requirements.md). Decisions: [decisions.md](decisions.md). Design: [architecture.md](architecture.md), which predates the 2026-12-07 product review and is revised in V-00. Effort is a rough guess.

Item numbers were reassigned on 2026-12-07 after the product review (oil alarms added, return timer dropped, timing screens and the install guide made required).

## Ground rules

- Branch `v2.1`, based on `v2`. Rebase onto `v2` whenever `v2` changes (the hardware fixes from #57 to #63 land there first). Do not merge before `v2` is merged to `main`.
- A behaviour change waits for its `Q-` decision. Record agreed decisions in [../decisions.md](../decisions.md).
- Every new decision in `lib/core` gets a native test. `pio test -e native` passes under ASan and UBSan after every item.
- A new or changed `[T]` line changes its Wokwi scenario in the same commit (CLAUDE.md).
- Per item run only the Wokwi part that covers it; the full suite at the end of a phase.
- Record `release` size after every phase in the table at the end of this file.
- Update the v2 docs in the same commit as the behaviour they describe; this folder holds the design and plan, not the final reference.

## Phase 0: decisions and design

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-00 | Agree Q-25, Q-27, Q-29 and Q-37 to Q-40 (they shape phases 1 to 3). Revise [architecture.md](architecture.md) for the agreed scope: mount confirmation, oil alarms, no return timer, room for the timing screens. Q-31 to Q-34 can wait for their phase; Q-28 and Q-42 before phase 6; Q-30 after phase 5; Q-35 and Q-41 are optional. | User | conversation, M |

## Phase 1: the mount

Result: the Mount setting exists, behind a confirmation. Cluster is v2. Dash shows the Oil screen and ignores the key and lock lines. A confirmed mount change restarts the device.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-01 | `Mount`, `Profile`, `CLUSTER_PROFILE`, `DASH_PROFILE`, `ProfileFor()`, `ApplyProfile()`; `ToString(Mount)` | new `test_profile`: masking clears key and lock for Dash only, lights untouched | S |
| V-02 | `Settings::mount`; NVS `cfg_system/mount`; load, save, invalid value replaced by default | `test_settings_store`: missing key gives Cluster, `Dash` round-trips, unknown value rewritten | S |
| V-03 | Navigator takes the profile | `test_navigator`: every existing case unchanged with `CLUSTER_PROFILE`; Dash: key or lock at boot does not skip the splash, key and lock during run do nothing, errors and lights as v2 | M |
| V-04 | Menu mount filter: rows per mount; System gains Mount; Default Panel Cluster only; About gains `Mount:` | `test_settings_menu`, `test_config_menu`: rows per mount, a choice on a filtered menu writes the right field | M |
| V-05 | `App`: read the mount once, log `[T] Mount: %s`; Dash start panel; on a confirmed, saved mount change log `[T] Mount change: restarting` and restart; on a failed save keep the running mount | Wokwi part 10 | M |
| V-06 | Mount confirmation (Q-23): a `ConfigMenu` confirm state, `Cancel` first, highlighted warning block, `[T] Mount change: cancelled`; `ConfigPanel` draws it in the warning colour | `test_config_menu`: choosing the other mount opens the confirm state, the same mount does not, Cancel saves nothing, Restart writes the mount, an override closes it without saving; Wokwi part 10 | M |

Verify: `pio test -e native`; all envs build; Wokwi parts 1, 4 and 6 (regression), new part 10.

Decisions needed: Q-22, Q-23, Q-24 (agreed).

## Phase 2: oil alarms

Result: low oil pressure and high oil temperature take over the display in both mounts, with user-set thresholds. The device knows when the engine has run.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-07 | `EngineDetector` (Q-29); `App` logs `[T] Engine: running`, `[T] Engine: stopped` | new `test_engine`: start after 2 s at 0.3 bar and not before; no start without a valid reading; stop after 5 s under 0.2 bar; a short dip does not stop; `has_run` stays true after a stop | S |
| V-08 | `OilAlarm` (pure): arming (Q-38), confirmation times, margins, acknowledge and re-fire (Q-39), no reading holds the state | new `test_oil_alarm`: no pressure alarm before the engine has run; fires after 1 s at or below the threshold; a stall fires; clears after 2 s past the margin; acknowledged does not re-fire until recovered; temperature fires at any time; invalid reading neither fires nor clears | M |
| V-09 | Settings `Alarm Below` (`cfg_oil_press/alarm`), `Alarm Above` (`cfg_oil_tempera/alarm`) (Q-40); gauge danger zones and danger colours follow them | `test_settings_store`, `test_settings_menu`; existing gauge tests with the default thresholds unchanged | M |
| V-10 | Navigator priority (Q-37): `PanelId::OilAlarm`, alarm inputs ahead of errors; acknowledge intent; `OilAlarmPanel` (Montserrat 24 until V-16); `[T] Oil alarm: ...` lines | `test_navigator`: alarm over every panel including Config and Error, pressure over temperature, restoration to the panel below, acknowledge, Dash and Cluster alike; Wokwi part 13 | M |

Verify: native tests; all envs; Wokwi parts 1, 2 and 6 (regression), new part 13.

Decisions needed: Q-29, Q-36 (agreed), Q-37, Q-38, Q-39, Q-40, Q-33 (for the alarm panel units).

## Phase 3: screens

Result: screens can be enabled per mount; a short press moves to the next one. The Readout screen exists in a first, plain form (Montserrat 24).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-11 | `PanelId` gains the screens (appended); `screen_set.h` (`SCREEN_ORDER`, `Effective`, `First`, `Next`, `Count`); `NavIntent::NextScreen`; `[T] Screen: next` | new `test_screen_set`: wrap, skip disabled, empty falls back, Oil forced in Cluster. `test_navigator`: NextScreen with one screen is a no-op; with several it moves and loads; ignored on overrides, Config, Splash; Config exit and restoration return to the current screen | M |
| V-12 | Settings: one mask per mount, Screens section with toggles, last Dash screen kept; Dash start panel | `test_settings_store`, `test_settings_menu` (refusal), `test_config_menu` (Screens rows per mount) | M |
| V-13 | `ScreenPanel` base; `OemOilPanel` derives from it; `format.h` (pressure, temperature, duration, units per Q-33); plain `ReadoutPanel` | new `test_format`: each unit, rounding, negative temperature, `--` for no value, durations over an hour | M |

Verify: native tests; all envs; Wokwi parts 1, 4, 5, new part 11.

Decisions needed: Q-25, Q-27, Q-28 (option A for now), Q-33.

## Phase 4: sessions

Result: run time, minimum and maximum and warm-up per session, with the provisional session rules (Q-30 deferred).

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-14 | `SessionTracker`, `SessionSnapshot` on top of `EngineDetector`; snapshot to `ScreenManager::Update()` | new `test_session`: extremes only after the settle time; a new start resets; stopped values stay | M |
| V-15 | `Warm At` setting (`cfg_oil_tempera/warm_c`); warm-up in the tracker; `[T] Warm-up: reached` | `test_session`: warm time, start already warm gives 0, once per session; `test_settings_store` | S |

Verify: native tests; Wokwi part 12.

Decisions needed: Q-30 (provisional), Q-31.

## Phase 5: the screens

Result: the oil and session screens in their final layout ([screens.md](screens.md)), and the oil alarm panel with large digits.

| ID | Item | Tests | Effort |
|---|---|---|---|
| V-16 | Digits font (Q-34); `ValueLabel` widget; Readout and oil alarm panel final layout | build all envs; size before and after | M |
| V-17 | `PressurePanel`, `TemperaturePanel`; full-size gauge specs | Wokwi part 11 extended to load each screen once | M |
| V-18 | `WarmUpPanel`, `SessionPanel` | Wokwi part 12 loads both | M |

Verify: native tests; all envs; Wokwi parts 11, 12 and 13; then the full suite (end of phase). Check each screen by eye in the Wokwi IDE (`debug-local`) in Day and Night.

Decisions needed: Q-32, Q-33, Q-34.

After this phase the core of v2.1 is complete: decide Q-30 (session reset).

## Phase 6: timing screens

Result: a stopwatch and a lap timer (at least), in both mounts. Required in v2.1.

| ID | Item | Effort |
|---|---|---|
| V-19 | Button grammar for screens with actions (Q-28): `ButtonFsm` or navigator change, with tests | M |
| V-20 | Stopwatch screen and its pure timer in `lib/core` | M |
| V-21 | Lap timer screen | M |

Tests and Wokwi part: defined once Q-28 and Q-42 are agreed.

Decisions needed: Q-28, Q-42.

## Phase 7: install guide

Required in v2.1. Can be written in parallel with any phase; finished before v2.1 is merged.

| ID | Item | Effort |
|---|---|---|
| V-22 | `docs/install.md` for both mounts, covering everything in [requirements.md](requirements.md#12-install-guide): parts, sender, power, Cluster install, Dash install, first power-on (mount, thresholds, units), checks before driving. Photos or diagrams under `docs/images`. Linked from the README and [../hardware.md](../hardware.md) | M, plus time at the car |

## Phase 8: optional

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-23 | Night Brightness, applied while the lights line is on | Q-35 | S |
| V-24 | Power from the key and lock signals with a self-hold (hardware and firmware) | Q-41, after V-26's boot time measurement | M to L |

## Phase 9: finish

| ID | Item | Effort |
|---|---|---|
| V-25 | Update the v2 docs where earlier items did not; diagrams 06 and 07; mark the v2.1 decisions agreed | S |
| V-26 | Full Wokwi suite; size table complete; bench checks as new GitHub issues: engine start and stop thresholds at idle and shut-down (Q-29); alarm thresholds and normal oil temperature under load (Q-40); the alarm takes over on the real board; readability of the 1.28 inch display outside the cluster in daylight and at night; Night Brightness level; the restart on a mount change; time from power-on to the first panel with key or lock active (Q-41) | S plus bench time |

## Testing

### Native suites

| Suite | New or changed | Covers |
|---|---|---|
| `test_profile` | new | profiles, `ApplyProfile` |
| `test_engine` | new | engine detection |
| `test_oil_alarm` | new | arming, firing, clearing, acknowledge |
| `test_screen_set` | new | screen order maths, `Effective` |
| `test_session` | new | sessions, warm-up |
| `test_format` | new | numbers and units for display |
| `test_navigator` | changed | Dash masking, oil alarm priority, NextScreen; all v2 cases unchanged |
| `test_settings_store` | changed | new keys, masks, thresholds, defaults on a v2 store |
| `test_settings_menu`, `test_config_menu` | changed | mount filter, mount confirmation, screen toggles, refusal |
| `test_types` | changed | new `PanelId` names, `ToString(Mount)` |

A "v2 store" fixture (the keys a v2 device holds, no v2.1 keys) proves an updated device loads as Cluster with v2 behaviour.

### Wokwi parts

Each part is about 60 to 100 s and boots fresh. Four new parts add about 5 to 7 minutes to a full run (about 16 to 18 minutes in total, from about 11). Parts 12 and 13 can be merged if the minutes matter.

| Part | File | Env | Covers |
|---|---|---|---|
| 10 | `scenario_automated_10_mount_dash.yaml` | `test-wokwi` | Boot shows `Mount: Cluster`. Config, System, Mount, Dash: the confirmation, Cancel: `Mount change: cancelled`. Again, Restart as Dash: `Mount change: restarting`, then `Mount: Dash`. Key line high: no `Override` line. Short press: `Screen: next`. Back to Cluster through the confirmation; key line acts again. |
| 11 | `scenario_automated_11_cluster_screens.yaml` | `test-wokwi` | Short press on Oil with no extras: no `Screen: next`. Config, Screens, enable Readout, Exit. Short press: `Screen: next`, `Panel loaded: ReadoutPanel`. Lock line during Readout: lock panel, then restore to Readout. |
| 12 | `scenario_automated_12_session.yaml` | `test-wokwi` | `Engine: running` from the pressure potentiometer. Temperature potentiometer above 80 °C: `Warm-up: reached`. Pressure to 0: `Engine: stopped`. In Dash, Warm-up and Session screens load. |
| 13 | `scenario_automated_13_oil_alarm.yaml` | `test-wokwi` | Engine running, then pressure potentiometer to 0: `Oil alarm: pressure low`, `Panel loaded: OilAlarmPanel`. Press: `Oil alarm: acknowledged`, the screen returns. Pressure back up, then temperature above the threshold: `Oil alarm: temperature high`; temperature down: `Oil alarm: cleared`. |

Before writing parts 10, 12 and 13, confirm in a short manual run that the Wokwi ESP32 keeps the serial session across `esp_restart()` (part 8 suggests it does) and that `set-control` on a potentiometer works with the CLI version CI pins (v0.29.1).

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The default Wokwi potentiometer values trigger an oil alarm | The 9 v2 parts break, because an alarm takes over the display | Check the `[T] Pressure reading` and `[T] Temperature reading` values in a part 1 log before phase 2. The pressure alarm only fires after a drop, which v2 parts never cause; the temperature must read below 100 °C |
| Navigator regression in the Cluster mount | v2 behaviour changes for every existing user | All v2 `test_navigator` cases and the 9 v2 parts must pass unchanged at every phase |
| An alarm that fires too often | The user acknowledges it by habit, or wants it off | Confirmation times and margins (Q-39); thresholds checked on the bench (V-26) |
| An alarm that does not fire | Engine damage | `test_oil_alarm` covers stall and loss of pressure; a bench check makes it fire on the real board |
| Menu filtering mixes table indices and row indices | A choice writes the wrong setting | `MenuRow::index` stays the table index; tests activate every row of every filtered menu |
| A stored mask bit changes meaning | Wrong screens after an update | `SCREEN_ORDER` is append-only, `static_assert`ed |
| Mount change while a save fails | Menu and running mount disagree | Restart only after a successful save; test with `InMemoryKeyValueStore::SetFailWrites()` |
| Engine thresholds wrong on the real sender | Sessions start late; the pressure alarm arms late | Constants in one place; bench check in V-26 |
| 1.28 inch display too small outside the cluster | Pod unreadable | Large digits font; bench check in V-26; a larger display is a separate project (Q-32) |
| The one-button grammar cannot carry the timing screens | Phase 6 stalls | Decide Q-28 and Q-42 early in phase 6, before code |
| Wokwi quota | Fewer scenario runs | Run per part; four new parts only |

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
| Phase 8 | | | | | |
