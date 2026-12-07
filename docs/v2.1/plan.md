# v2.1 plan

Work items `V-nn`, in phases. Each phase leaves the firmware shippable: the Cluster mount with default settings behaves as v2 after every phase, and the 9 v2 Wokwi parts keep passing.

Design: [architecture.md](architecture.md). Behaviour: [requirements.md](requirements.md). Decisions: [decisions.md](decisions.md). Effort is a rough guess.

## Ground rules

- Branch `v2.1`, based on `v2`. Rebase onto `v2` whenever `v2` changes (the hardware fixes from #57 to #63 land there first). Do not merge before `v2` is merged to `main`.
- A behaviour change waits for its `Q-` decision. Record agreed decisions in [../decisions.md](../decisions.md).
- Every new decision in `lib/core` gets a native test. `pio test -e native` passes under ASan and UBSan after every item.
- A new or changed `[T]` line changes its Wokwi scenario in the same commit (CLAUDE.md).
- Per item run only the Wokwi part that covers it; the full suite at the end of a phase.
- Record `release` size after every phase in the table at the end of this file.
- Update the v2 docs in the same commit as the behaviour they describe (list in [architecture.md](architecture.md#v2-docs-that-change-when-this-lands)); this folder holds the design and plan, not the final reference.

## Phase 0: decisions

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-00 | Agree Q-22, Q-23, Q-24, Q-25, Q-27 and Q-28 (they shape phases 1 and 2). Q-26, Q-29 to Q-34 can wait for their phase; Q-35 is optional. | User | conversation |

## Phase 1: the mount

Result: the Mount setting exists. Cluster is v2. Dash shows the Oil panel and ignores the key and lock lines. A mount change restarts the device.

| ID | Item | Files | Tests | Effort |
|---|---|---|---|---|
| V-01 | `Mount`, `Profile`, `CLUSTER_PROFILE`, `DASH_PROFILE`, `ProfileFor()`, `ApplyProfile()`; `ToString(Mount)` | `lib/core/.../profile.h`, `types.h` | new `test_profile`: masking clears key and lock for Dash only, lights untouched; `ProfileFor` | S |
| V-02 | `Settings::mount`, `MOUNTS` options; NVS `cfg_system/mount` (string); load, save, invalid string replaced by default | `settings.h`, `settings_store.h` | `test_settings_store`: missing key gives Cluster, `Dash` round-trips, unknown string rewritten, only the changed field is written | S |
| V-03 | Navigator takes the profile: new `Begin()` signature, `ApplyProfile()` at the top of `Begin()` and `Step()` | `navigator.h`, `screen_manager.*` | `test_navigator`: every existing case unchanged with `CLUSTER_PROFILE`; new Dash cases: key or lock at boot does not skip the splash, key and lock during run do nothing, errors still load the error panel and restore to the user panel, lights still change the theme | M |
| V-04 | Menu mount filter: `mounts` on `SettingField` and `SettingSection`; `ConfigMenu` takes the running mount; System gains Mount (both), Default Panel becomes `FOR_CLUSTER`; About gains `Mount:` | `settings_menu.h`, `config_menu.h`, `config_panel.cpp`, `constants.h` | `test_settings_menu`, `test_config_menu`: rows per mount, `MenuRow::index` still the table index, Activate on a filtered menu writes the right field | M |
| V-05 | `App`: read the mount once, log `[T] Mount: %s`; Dash start panel `Oil`; on a saved mount change log `[T] Mount change: restarting`, `Serial.flush()`, `esp_restart()`; on a failed save put the running mount back | `app.*`, `settings_service.*`, `test_events.h` | Wokwi part 10 (below) | M |

Verify: `pio test -e native`; all envs build; Wokwi parts 1 and 6 (regression), new part 10.

## Phase 2: the rotation

Result: screens can be enabled per mount; short press cycles; Cluster returns to Oil by itself. The Readout screen exists in a first, plain form (Montserrat 24) so the rotation has something to rotate to.

| ID | Item | Files | Tests | Effort |
|---|---|---|---|---|
| V-06 | `PanelId` gains the five screens (appended); `screen_set.h` (`SCREEN_ORDER`, `BitOf`, `Effective`, `First`, `Next`, `Count`); `NavIntent::NextScreen`, `ReturnHome`; `Navigator::SetScreens()`; `NavEventKind::ScreenNext`, `ScreenAutoReturn`; `[T] Screen: next`, `[T] Screen: auto return` | `types.h`, `screen_set.h`, `navigator.h`, `screen_manager.cpp`, `test_events.h` | new `test_screen_set`: wrap, skip disabled, empty falls back, Oil forced in Cluster. `test_navigator`: NextScreen with one screen is a no-op (no event, no load); with several it moves and loads; ignored on Config, Error, Key, Lock, Splash; Config exit and restoration return to the current screen; `SetScreens` drops a disabled current screen to `First()`; ReturnHome only from an extra screen | M |
| V-07 | Settings: `cluster_screens`, `dash_screens`, `cfg_screens` namespace; `ScreenToggle<>` fields with `allowed` (last Dash screen kept); Screens section; Dash start panel `First(Effective(dash_screens))` | `settings.h`, `settings_menu.h`, `settings_store.h`, `config_panel.cpp`, `app.cpp` | `test_settings_store` (masks, invalid bits rewritten, empty Dash mask rewritten), `test_settings_menu` (toggle flips one bit, refusal), `test_config_menu` (Screens rows per mount) | M |
| V-08 | `ScreenPanel` base (short `NextScreen`, long `OpenConfig`, `SetData`, `ApplySettings`, theme check); `OemOilPanel` derives from it; `format.h` (pressure, temperature, duration into a fixed buffer, units per Q-33); plain `ReadoutPanel` | `include/ui/screen_panel.h`, `oem_oil_panel.*`, `readout_panel.*`, `lib/core/.../format.h`, `screen_manager.*` | new `test_format`: each unit, rounding, negative temperature, `--` for no value, durations over an hour | M |
| V-09 | `ReturnTimer`; `return_s` setting (`FOR_CLUSTER`); `App` wiring; `ScreenManager::RequestReturnHome()` | `return_timer.h`, `settings*.h`, `app.cpp`, `screen_manager.*` | new `test_return_timer`: due after the time, restart on press and on panel change, never on home, never when Off, millis wrap | S |

Verify: native tests; all envs; Wokwi parts 1, 4, 5 (Config and the Oil short press), new part 11.

Decisions needed: Q-25, Q-26, Q-27, Q-28, Q-33.

## Phase 3: sessions

Result: the device knows when the engine runs and keeps run time, minimum and maximum and warm-up per session.

| ID | Item | Files | Tests | Effort |
|---|---|---|---|---|
| V-10 | `EngineDetector`, `SessionTracker`, `SessionSnapshot`; `App` updates it after the sensors and logs `[T] Engine: running`, `[T] Engine: stopped`; snapshot to `ScreenManager::Update()` | `lib/core/.../session.h`, `app.cpp`, `screen_manager.*`, `test_events.h` | new `test_session`: start after 2 s at 0.3 bar and not before; no start without a valid reading; stop after 5 s under 0.2 bar; a dip shorter than 5 s does not stop; extremes only after the settle time; a new start resets; stopped values stay | M |
| V-11 | `warm_at_c` setting under Oil Temp. (`cfg_oil_tempera/warm_c`); warm-up in the tracker; `[T] Warm-up: reached` | `settings*.h`, `session.h` | `test_session`: warm time, start already warm gives 0, once per session; `test_settings_store` | S |

Verify: native tests; Wokwi part 12. Note: the Wokwi pressure potentiometer (`pot1`, `value` 330) is not driven by the scenarios. If it reads above 0.3 bar (about 1.09 V at the pin, roughly 2.8 bar, assuming the part's default range, which [../hardware.md](../hardware.md) notes is not verified), every Wokwi run prints `[T] Engine: running` about 2 s after the first reading. Check the `[T] Pressure reading` value in a part 1 log first. An extra line does not affect the existing parts, which do not wait for it; part 12 can use it.

Decisions needed: Q-29, Q-30, Q-31.

## Phase 4: the screens

Result: all five new screens in their final layout ([screens.md](screens.md)).

| ID | Item | Files | Tests | Effort |
|---|---|---|---|---|
| V-12 | Digits font (Q-34): generate with `lv_font_conv`, record the command, add `src/fonts`, exclude it from `check_format.sh`; `ValueLabel` widget; Readout final layout | `src/fonts/*`, `tools/`, `value_label.*`, `readout_panel.*` | build all envs; size before and after | M |
| V-13 | `PressurePanel`, `TemperaturePanel`; `PRESSURE_FULL_GAUGE`, `TEMPERATURE_FULL_GAUGE`; `Gauge` gains tick labels if needed | `pressure_panel.*`, `temperature_panel.*`, `gauge*.h/.cpp` | Wokwi part 11 extended to load each screen once | M |
| V-14 | `WarmUpPanel` (enable `LV_USE_ARC`, or an `lv_scale` section), `SessionPanel` | `warm_up_panel.*`, `session_panel.*`, `lv_conf.h` | Wokwi part 12 loads both | M |

Verify: native tests; all envs; Wokwi parts 11 and 12; then the full suite (end of phase). Check each screen by eye in the Wokwi IDE (`debug-local`) in Day and Night, since the scenarios check log lines, not pixels.

Decisions needed: Q-32, Q-33, Q-34.

## Phase 5: optional

| ID | Item | Needs | Effort |
|---|---|---|---|
| V-15 | Night Brightness (`cfg_style_manag/night_bright`), applied while the lights line is on | Q-35 | S |
| V-16 | Stopwatch screen. Revisit Q-28 first: the one-button grammar has no free gesture today | A new Q- decision | M to L |

## Phase 6: finish

| ID | Item | Effort |
|---|---|---|
| V-17 | Update the v2 docs ([list](architecture.md#v2-docs-that-change-when-this-lands)) where earlier items did not; diagrams 06 and 07; mark the v2.1 decisions agreed | S |
| V-18 | Full Wokwi suite; size table complete; bench checks for the Dash mount as new GitHub issues: engine start and stop thresholds against the real sender at idle and at shut-down (Q-29), readability of the 1.28 inch display on the dash in daylight and at night, Night Brightness level, the restart on a mount change on the real board | S plus bench time |

## Testing

### Native suites

| Suite | New or changed | Covers |
|---|---|---|
| `test_profile` | new | profiles, `ApplyProfile` |
| `test_screen_set` | new | rotation maths, `Effective` |
| `test_return_timer` | new | Return to Oil |
| `test_session` | new | engine detection, sessions, warm-up |
| `test_format` | new | numbers and units for display |
| `test_navigator` | changed | Dash masking, NextScreen, ReturnHome, SetScreens; all v2 cases unchanged |
| `test_settings_store` | changed | new keys, masks, defaults on a v2 store |
| `test_settings_menu`, `test_config_menu` | changed | mount filter, screen toggles, refusal |
| `test_types` | changed | new `PanelId` names, `ToString(Mount)` |

A "v2 store" fixture (the keys a v2 device holds, no v2.1 keys) proves an updated device loads as Cluster with v2 behaviour.

### Wokwi parts

Each part is about 60 to 100 s and boots fresh. Three new parts add about 4 to 5 minutes to a full run (about 15 to 16 minutes in total, from about 11).

| Part | File | Env | Covers |
|---|---|---|---|
| 10 | `scenario_automated_10_mount_dash.yaml` | `test-wokwi` | Boot shows `Mount: Cluster`. Config, System, Mount, Dash: `Mount change: restarting`, then `Mount: Dash` after the restart. Key line high: no `Override` line, the screen stays. Short press: `Screen: next`. Config, System, Mount, Cluster: restart back, key line acts again. |
| 11 | `scenario_automated_11_cluster_screens.yaml` | `test-wokwi` | Short press on Oil with no extras: no `Screen: next`. Config, Screens, enable Readout (and in phase 4 Pressure, Temperature), Return to Oil 10 s, Exit. Short press: `Screen: next`, `Panel loaded: ReadoutPanel`. Wait: `Screen: auto return`, `Panel loaded: OemOilPanel`. Lock line during Readout: lock panel, then restore to Readout. |
| 12 | `scenario_automated_12_session.yaml` | `test-wokwi` | `Engine: running` from the default pressure potentiometer. `set-control` on the temperature potentiometer to read above 80 °C: `Warm-up: reached`. Pressure potentiometer to 0: `Engine: stopped`. In Dash, Warm-up and Session screens load. |

Each part is a separate simulator session started from the firmware image, so part 10's stored mount should not carry into other parts. Confirm this once (a part run after part 10 must log `Mount: Cluster`).

Before writing parts 10 and 12, confirm in a short manual run that the Wokwi ESP32 keeps the serial session across `esp_restart()` (part 8 suggests it does: it waits through two restarts) and that `set-control` on a potentiometer works with the CLI version CI pins (v0.29.1).

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| Navigator regression in the Cluster mount | v2 behaviour changes for every existing user | Masking keeps v2 paths intact; all v2 `test_navigator` cases and the 9 v2 parts must pass unchanged at every phase |
| Menu filtering mixes table indices and row indices | A choice writes the wrong setting | `MenuRow::index` stays the table index; tests activate every row of every filtered menu |
| A stored mask bit changes meaning | Wrong screens after an update | `SCREEN_ORDER` is append-only, `static_assert`ed |
| Mount change while a save fails | Menu and running mount disagree | Restart only after a successful save; revert in memory otherwise; test with `InMemoryKeyValueStore::SetFailWrites()` |
| Engine thresholds wrong on the real sender | Sessions start late, or end at hot idle | Constants in one place; bench check in V-18 |
| 1.28 inch display too small on the dash | Pod unreadable | Large digits font; bench check in V-18; a larger display is a separate project (Q-32) |
| Wokwi quota | Fewer scenario runs | Run per part; three new parts only |

## Size

| After | text | data | bss | total | Change from v2 (727,632 B) |
|---|---|---|---|---|---|
| v2 (R-10) | 463,619 | 253,020 | 10,993 | 727,632 | |
| Phase 1 | | | | | |
| Phase 2 | | | | | |
| Phase 3 | | | | | |
| Phase 4 | | | | | |
| Phase 5 | | | | | |
