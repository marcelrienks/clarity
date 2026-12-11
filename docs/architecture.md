# Architecture

How the firmware is put together. For what it does, see [requirements.md](requirements.md); for why decisions went the way they did, see [decisions.md](decisions.md). Diagrams of the main flows (boot, loop pass, input, navigation, screens, sensing, gauge motion, errors, display) are in [diagrams/](diagrams/README.md).

## Principles

- **Functional core, imperative shell.** Decisions (which panel, which theme, which button event, which sensor value) are pure functions or small state machines over plain values and a time argument. Only the shell touches GPIO, ADC, NVS and LVGL.
- **Explicit composition.** `App` builds one object graph and passes dependencies by reference. No factories, no singletons, and no mutable globals beyond four file-scope ones: the `std::optional<App>` in `main.cpp`, the `boot_guard` in RTC memory (`app.cpp`), the repeat-suppression state inside `log_t_impl` and the pin and log pointers of `test_inject` (test builds only).
- **One owner per resource.** `App` owns everything long-lived. `Panel` owns its LVGL screen. `ScreenManager` owns the panels.
- **One transition point.** Only `ScreenManager` changes the active screen: `Begin()` for the first panel, `Apply()` for every later transition. Panels return an intent; they never switch screens. (The fatal fault screen is drawn by `App` straight on the display, with no panel.)
- **No heap churn in steady state.** Long-lived objects are built once. The per-pass path (input sampling, button state machine, sensor windows, `Navigator::Step()` and its fixed-size `NavStep`, `ErrorLog`, the `ErrorView` change check) uses fixed-size state and does not allocate. Allocation happens only on an event, and all of it is small: LVGL objects on panel `Enter()`, LVGL's own allocations for an animation start, a style change or a label text change, and, in Config, one rebuild per button press (`core::ConfigMenu` rebuilds a `std::vector<MenuRow>` of `std::string`, and `ConfigPanel::ShowMenu()` and `MenuWheel::SetItems()` each copy the labels). A debug build's error button also builds a `std::string`. `ConfigMenu` is the only `lib/core` code that allocates (the test-only `InMemoryKeyValueStore` aside); `SettingsStore`, `Navigator`, `ErrorLog` and the sensor chain do not.
- **Interfaces only at real seams.** The only interface in `lib/core` is `KeyValueStore` (NVS in firmware, in memory in tests).
- **One thread.** `setup()`, `Tick()` and LVGL all run on the Arduino loop task. There is no mutex. Anything from another task must go through a queue that `Tick()` drains.

## Layers

```mermaid
flowchart TB
    subgraph app["src/app (composition root)"]
        App
        Inputs
        OilSensors["OilSensors (OilPressureSensor, OilTemperatureSensor)"]
        SettingsService
    end
    subgraph ui["src/ui, src/panels (LVGL)"]
        ScreenManager --> Panels
        ScreenManager --> Theme
        Panels --> Widgets["Gauge, IconView, MenuWheel, ErrorView"]
        Panels --> Theme
        Widgets --> Theme
    end
    subgraph hal["src/hal (Arduino, IDF, LovyanGFX)"]
        BoardIo["BoardIo (GPIO, ADC)"]
        NvsStore["NvsStore"]
        DisplayDriver["DisplayDriver (LovyanGFX, LVGL display, backlight)"]
    end
    subgraph core["lib/core (pure C++, host-tested)"]
        InputSampler["InputSampler, DebouncedInput, ButtonFsm"]
        GaugeMotion
        DisplayPolicy["ResolveDisplay, EffectiveTheme"]
        AnalogChannel["AnalogChannel, transfers, front end limits"]
        BootGuard["BootGuard"]
        Navigator["Navigator (screens, modes, notifications, press routing)"]
        Settings["Settings, SettingsStore, SettingsMenu, MenuNavigator, ConfigMenu"]
        Units["units.h (RoundToInt32; unit conversions not used yet)"]
        ErrorLog
        KeyValueStore
    end
    App --> ui
    App --> hal
    Inputs --> BoardIo
    OilSensors --> BoardIo
    SettingsService --> NvsStore
    ScreenManager -- "SettingsService&" --> SettingsService
    Panels -- "ConfigPanel: SettingsService&" --> SettingsService
    App -- "OilReadings (by value)" --> ScreenManager
    App --> core
    ui --> core
    hal --> core
    NvsStore -. implements .-> KeyValueStore
```

| Layer | Path | May include | Must not include |
|---|---|---|---|
| core | `lib/core` | C++ standard library | Arduino, LVGL, FreeRTOS, ESP-IDF |
| hal | `src/hal` | core, Arduino, IDF, LovyanGFX | LVGL (except `DisplayDriver`), ui |
| ui | `src/ui`, `src/panels` | core, LVGL, `app/settings_service.h` (`ScreenManager` and `ConfigPanel` take a `SettingsService&`) | hal, Arduino |
| app | `src/app` (including `Inputs`, `SettingsService` and the oil sensors), `src/main.cpp` | everything | |

`include/utilities` (`log_t`, `ReportError`, the test hooks) and `include/definitions` (constants, version) are shared by the firmware layers. `ReportError` includes `Arduino.h`, so `src/ui` and `src/panels` use only `utilities/logging.h`.

`tools/check_layering.sh` fails CI if `lib/core` includes a platform header, if `src/ui` or `src/panels` (and their headers) include a `hal/` header or `Arduino.h`, or if `src/hal` includes a `ui/` or `panels/` header. It checks direct includes only: `ui` reaches `hal::NvsStore` through `app/settings_service.h` without tripping it. Code in `src` and `include` is in `namespace clarity` (`src/hal` in `clarity::hal`, though `DisplayDriver` is `clarity::DisplayDriver`); `lib/core` is `clarity::core`.

Headers: `lib/core/include/clarity/core/`, `include/` for firmware code (`include/panels`, `include/ui`, `include/app`, `include/utilities`, `include/definitions`, `include/icons`) and beside the sources in `src/hal`. `lib/core` is compiled for both the firmware and the `native` test environment.

## Runtime

`main.cpp` constructs `std::optional<clarity::App>` in `setup()` (after logging `Clarity <version> (<type> build)`), calls `Begin()` and on failure `EnterFatalState()`; `loop()` calls `Tick()` once the optional holds an `App`.

Construction order in `App`: `ErrorLog`, `BoardIo`, `DisplayDriver`, `SettingsService`, `Inputs`, `OilSensors`, `Theme`, `ScreenManager`. Constructors only wire references. `Begin()` does the work, LVGL first:

1. Log the reset reason; `BootGuard::OnBoot()` counts unexpected resets (panic, watchdog; a brownout or software restart is not one) in RTC memory (Q-19); enable the loop watchdog (`enableLoopWDT()`, 5 s default), so a hung `Tick()` ends in a reset.
2. With `CLARITY_TEST_FAIL_INIT`, log `[T] Test: forced init failure` and fail here (F02), before the display exists. Otherwise `DisplayDriver::Begin()` (LovyanGFX init, two draw buffers, `lv_init`, tick from `millis()`, the LVGL display). Failure is fatal (F01).
3. If `BootGuard` reports a crash loop, stop here (F03). The display is up, so the fault screen can show.
4. `BoardIo::Begin()` (ADC resolution and attenuation).
5. `SettingsService::Begin()`: NVS init (an erase or a failed init queues a warning), migrate, load.
6. `[T] System ready`. A warning is queued after an unexpected reset.
7. `Theme::Init()` (Day), `test_inject::Begin()`, settings go to their consumers (backlight, button debounce and long-press time, oil sensors, oil panel and splash), `Inputs::Begin()` configures the pins and seeds every input from its first read.
8. `ScreenManager::Begin()` picks the first panel from those inputs: a key or lock notification, else the first screen (Oil) in view mode, behind the splash. Show Splash is read here, once: a change in Config applies from the next boot. The Default Panel setting is no longer used.

One `Tick()`:

```mermaid
sequenceDiagram
    participant L as loop
    participant I as Inputs
    participant O as OilSensors
    participant S as ScreenManager
    participant P as Panel
    participant E as ErrorLog
    L->>L: BootGuard::OnTick(now)
    L->>I: Sample(now)
    Note over L: the button event is logged here, acted on in Apply()
    L->>E: Expire(now)
    L->>O: Update(now)
    Note over L: debug error edge and test_inject::Poll() report errors here
    L->>S: Apply(now, vehicle, button, inputs)
    Note over S: the navigator decides the notification, then the press; the press cancel; the press to an active screen; the events (logs, theme); at most one panel load (Enter next, Exit previous)
    L->>L: ApplySettingsOnChange()
    L->>O: Readings()
    L->>S: Update(now, readings)
    S->>P: Update(now)
    L->>L: lv_timer_handler() (the only call)
    L->>L: delay(1..10 ms)
```

The debug error button, injected test errors, the error expiry and the oil sensors run before `Apply()`, so an error or sensor warning is seen in the pass that raises it, and a press completing in that pass is dropped (Q-58). A settings change (a revision counter on `SettingsService`) is applied right after `Apply()` and reaches its consumers before `ScreenManager::Update()`. The long-press time is refreshed from the settings at the start of every pass.

### Fatal state

If `Begin()` fails, `EnterFatalState()` shows a minimal LVGL fault screen (`System fault` over `F<code>`, two digits, drawn straight on `DisplayDriver`'s screen with a single `lv_refr_now()`) when `DisplayDriver::IsReady()`. In practice only F03 shows it: F01 means the display did not come up and F02 is raised before it starts. It logs `[T] Fatal: restarting` or `[T] Fatal: staying on the fault screen`. `Tick()` then does nothing but wait and, when restarting, call `esp_restart()` after 10 s.

`core::BootGuard` (state in RTC memory, which survives every reset except a power cycle) counts consecutive failed starts (Q-19). A start fails when init fails, or when a panic or watchdog reset happens before the device has run for 30 s. The count returns to zero once `Tick()` sees 30 s of uptime, so a crash after a long good run is not counted. At 3 failed starts the restarts stop and the device stays on the fault screen until power is cycled. A power-on reset clears the state explicitly.

| Code | Meaning |
|---|---|
| F01 | Display init failed |
| F02 | Init failure forced by the test build |
| F03 | Crash loop: 3 runs in a row ended by a panic or watchdog reset before 30 s of uptime. Shown without counting the start again |

## Input and display decisions (lib/core)

- `Inputs` (app) reads the pins through `BoardIo` once per pass and feeds `InputSampler`. Key present, key not present, lock, lights (GPIO 25, 26, 27, 33) and the button (GPIO 32) are active high with the internal pull-down; the debug error line (GPIO 34) is read only under `CLARITY_DEBUG`. No interrupts. Pins are in `src/hal/board.h`.
- `DebouncedInput` is a stable-for-N-ms filter; its first sample seeds the state, so a line active at boot is seen at once. `InputSampler` holds one per line (vehicle lines 30 ms, button 20/50/100 ms from settings) and a `ButtonFsm`. After the debounce it wraps key present, key not present and lock in a `LineHold` (Q-50): a held line reads on from its first debounced rise until it has been debounced off for `LINE_OFF_HOLD_MS` (2000 ms), and an on during the hold restarts it. Lights is not held. `Vehicle()` returns the held states.
- `ButtonFsm` turns the debounced level into `Short` (release after at least 50 ms and before the long-press time) or `Long` (fires while held, once, at the long-press time). `PressStart()` gives the time the button went down for the press last reported. `Cancel()` drops the press in progress: nothing more is reported until the button is released, and it returns true when a press was in progress. `InputSampler` forwards both as `PressStart()` and `CancelPress()`.
- The debug error line (GPIO 34, input only, no internal pull, needs the external pull-down) counts as an edge after 3 consecutive high samples, and a line already high at boot is not an edge. A debug build reports a warning, an error and a critical error per edge. `CLARITY_TEST_INJECT_ERROR` builds report one error on the same pin instead (`test_inject`, see [test.md](test.md)).
- `ResolveDisplay(inputs, errors_active)` and `EffectiveTheme(request, inputs)` (`display_policy.h`) are v2 helpers the navigator no longer calls: the notification rules in `notification.h` (`Notifications`, `ThemeFor()`) replace them. They stay tested in `test_display_policy` until the cleanup.

## Screens

`ScreenManager` owns six long-lived panels: `SplashPanel`, `OemOilPanel`, `KeyPanel`, `LockPanel`, `ErrorPanel`, `ConfigPanel` (`PanelId`: Splash, Oil, Config, Error, Key, Lock). Two display concepts share them (Q-46): **screens** (`OemOilPanel`, `ConfigPanel`, derived from `ScreenPanel`) are what the user moves through, in view mode or active mode; **notifications** (`ErrorPanel`, `KeyPanel`, `LockPanel`, derived from `NotificationPanel`) are what the system puts over them.

- `Panel` base: `Enter(theme)` creates the screen, calls `Build()` and loads it; `Exit()` deletes the screen and everything on it. Only `Exit()` deletes LVGL objects. Panels own no `lv_timer`; time-based work lives in `Update(now)`. `Panel` has no press handler.
- `ScreenPanel` adds `SetMode()` (before `Enter()` and on each mode change; `OnModeChanged()` shows the layer for the mode, with no reload), `OnActiveButton(press, now)` (answers `Stay` or `Deactivate`), `OnDeactivated(now)` and a `FlashNoActions()` hook (the mode ring arrives later). `NotificationPanel` gives every notification the same hint in the same place.
- Swap order: the next panel is entered (loading its screen) before the previous one is exited, so the active screen is never the one being deleted.
- The decisions are in `core::Navigator` (`lib/core`, tested in `test_navigator`), the shell is `ScreenManager`. `Navigator::Step(in, errors, press)` returns a `NavStep`: the events it decided in order (each log line, theme change and requested transition), at most one panel to load, and what the shell must do with the press (`cancel_press`, `route_to_panel`, `skip_splash`, `flash_no_actions`). `ScreenManager` logs the events as the `[T]` lines, applies the theme and performs the load. No LVGL and no logging in the navigator. `NavIntent` and `Panel::OnButton()` are gone.
- Each pass the navigator first decides the notification without the press: `Notifications::Update()` from the key and lock lines, then the top active, undismissed notification (the error log's `Top()`, else key, else lock), else the current screen. If that differs from what is shown (another source, another error serial, another key state, a notification appearing or leaving) the change was not caused by the press: `cancel_press` is set and the press of this pass is dropped (Q-52, Q-58). A notification over an active screen deactivates it first (Q-53).
- Otherwise the press is routed against what is shown. A screen in view mode: short is the next screen (`Next()` over the screen mask, Config last, wrapping; nothing with one screen), long activates a screen with actions or flashes "no actions". A screen in active mode: the shell hands the press, with its start time, to `OnActiveButton()`, and `Deactivate` goes back to `Navigator::Deactivate()` in the same pass. A notification: short dismisses it (an error entry is removed, Key or Lock hidden until its line or key state changes), long dismisses all. What shows after a dismiss is decided in the same pass and cancels nothing.
- Nothing holds a notification back except the splash (Q-06): the splash short press skips it (`SplashPanel::Skip()`, the first screen loads in that pass), a long press is ignored, and a splash that ends by itself cancels a press in progress.
- There is no restoration step: when a notification leaves, the same rule shows the next one (`Restore: override still active`) or the current screen in view mode (`Restore: <panel>`). The theme follows what is shown (`ThemeFor()`: Error for errors, the lights theme otherwise) and is applied every pass. The lines are acted on every pass, also while the error panel shows.
- A key state change reloads the key panel in place (recolour).
- `ScreenManager::Apply()` runs the step, cancels the press in progress (`InputSampler::CancelPress()`, logging `Button: cancelled` when one was in progress or the press of this pass was dropped), hands the press to the active screen, executes the events and the load, and marks the shown error (`ErrorLog::MarkShown()`) so its expiry starts. The screen order is Oil, Config until the mount profile and the screen toggles arrive.

| Panel | Short press | Long press |
|---|---|---|
| `SplashPanel` | Skips the rest of the splash (logs `Splash: skipped`) | Ignored |
| Screen in view mode (`OemOilPanel`, `ConfigPanel`) | Next screen, wrapping | Activate (Config), or flash no actions (Oil) |
| `ConfigPanel`, active | Highlights the next row | Runs the row's action; Exit answers `Deactivate` |
| Notification (`ErrorPanel`, `KeyPanel`, `LockPanel`) | Dismiss the one shown | Dismiss all |

Panel contents:

- `SplashPanel`: the label `Clarity` fades in, holds 500 ms, fades out, then a 200 ms blank pause. Each fade lasts (duration setting - 500 ms) / 2. Only the label fades, not the screen, because a screen fade redraws the whole display every frame. Driven by `Update(now)`; the clock starts at the first `Update()` after `Enter()`.
- `OemOilPanel`: two `Gauge`s drawn over each other (pressure on the left, 0 to 6.0 bar in 0.1 bar units, danger at 0.5 bar and below; temperature on the right, 0 to 120 °C, mirrored scale, danger from 100 °C), from `GaugeSpec`s in `ui/gauge_specs.h`. Every `Update()` restyles on a theme change, applies a changed dead-band setting, and hands a gauge its reading only when that gauge is not animating. `GaugeMotion` (core) decides: a change smaller than the dead-band leaves the needle alone, the first reading animates from the scale minimum (from the maximum when above the scale), the dead-band is measured from the last animated-to value. The needle animation takes 750 ms.
- `KeyPanel` / `LockPanel`: one `IconView` and the hint `short: hide, long: all` (an A8 icon recoloured from the palette). `KeyPanel::SetState()` is called by `ScreenManager` before `Enter()` and on a key state change; it logs `Key icon: green` (present) or `Key icon: red` (not present or inactive) each time the colour is applied.
- `ErrorPanel` / `ErrorView`: see Errors.
- `ConfigPanel`: in view mode a label `SETTINGS`, in active mode the menu wheel (see below). Every activation resets the menu to its main menu.

### Config menu internals

- `core::ConfigMenu` (`lib/core`, header only, tested in `test_config_menu`) owns a `MenuNavigator` (level Main, Section or Options, section, item), an About flag, the current rows (`std::vector<MenuRow>`: label, `MenuRowKind`, index), the title and the highlighted row. `Rebuild()` runs on every navigation and on `Refresh()` and always highlights row 0. The main menu is the sections, About and Exit (no Back); a section menu is `Label: value` rows (`?` if the stored value is not in the list) and Back; an option list marks the current value with `> ` (the others `  `) and ends with Back; About is read-only `Version:` and `Build:` rows and Back. The fixed texts come from `ConfigPanel` in a `MenuText`.
- `Next()` highlights the next row and wraps. `Activate(settings)` moves the menu for the highlighted row and returns a `MenuAction` (`None`, `EnteredSection`, `OpenedOptions`, `Toggle`, `ChooseOption`, `OpenedAbout`, `ReturnedToSection`, `ReturnedToMain`, `Exit`). `Toggle` and `ChooseOption` carry the field and option index; the menu never writes settings. After `ChooseOption` the menu is already back at the section menu. Back from an option list goes to its section menu, from a section menu or About to the main menu.
- `ConfigPanel::Build()` resets the menu to the main menu (every visit starts on top), colours the screen with `menu_background` and builds the wheel. `ShowMenu()` copies the row labels to a `std::vector<std::string>` and sets title, items and index on the wheel. A short press calls `Next()`, moves the wheel and logs `ConfigPanel: <row label> option highlighted`, where the row label is the whole row text (`Update Rate (ms): 500`). A long press calls `Activate()` and then, by action: draw and log the section, option list or About; for `Toggle` and `ChooseOption`, `Write()` copies the `Settings`, calls the field's `set` and passes the copy to `SettingsService::Update()` (which saves; the next `Tick()` applies the revision), refreshes the menu (highlight back to row 0) and logs `Applying <field> setting <option>` and `Returned to section <title> menu` for a choice (a toggle logs nothing); `Exit` logs and returns `ExitConfig`. `Update()` restyles the wheel when the active theme changes.
- `MenuWheel` (`ui`) draws five `lv_label` rows (`VISIBLE_ROWS`, centre row 2) in a round container with a title and the hint `Short: Next | Long: Select`. It keeps a copy of the item strings and an index. Row `i` shows item `(index - 2 + i + count) % count`, so the list wraps and a list shorter than five rows repeats items. The centre row is 20 pt with a background, border and radius; the rows at distance 1 and 2 are 14 pt and 12 pt, 35 % fainter per step, and the item colour is darkened 30 % per step (at least 20 % is kept). `SetItems()` keeps the index when it is still in range, else goes to 0; `SetIndex()` ignores an out-of-range index; both redraw, so `ShowMenu()` redraws twice. `Restyle()` recolours everything from a palette. It knows nothing of what an item does.

Widgets (`Gauge`, `IconView`, `MenuWheel`, `ErrorView`) hold non-owning `lv_obj_t` pointers valid from `Build()` until `Exit()`. Animations use an object of the panel's tree as their var, so LVGL removes them when the tree is deleted. `Theme` holds the three palettes (Day, Night, Error) and the shared `lv_style_t` objects.

## Sensing

`OilSensors` (app) owns `OilPressureSensor` and `OilTemperatureSensor` and samples both on every `Tick()`, whichever panel is shown (Q-21): a sensor warning can therefore raise the error panel over Key, Lock or Config, and the filters stay current. `OilSensors::Readings()` returns a plain `core::OilReadings`, which `ScreenManager::Update()` hands to the oil panel by value; the panel only maps the readings onto the gauge scales and the gauge applies the dead-band. `OilSensors::ApplySettings()` passes each sensor's sample period, offset and scale. Each sensor wraps a `core::AnalogChannel`:

1. `BoardIo::AnalogReadMilliVolts()` (eFuse-calibrated).
2. Window average over the sample period (per-sensor setting).
3. Plausibility limits on the window mean (`PRESSURE_LIMITS` 150 to 3050 mV, `TEMPERATURE_LIMITS` 20 to 3050 mV, in `analog_front_end.h`); outside them one `SensorImplausible` warning per episode, and the last good value is held. The upper limit is 3050 mV, under the ADC saturation near 3100 mV, so an open NTC (3300 mV) or a pressure sender stuck at 5 V (3333 mV) reads as saturated and is rejected (Q-18).
4. Transfer function (`LinearTransfer` for pressure, a `TableTransfer` built from the NTC datasheet for temperature), then calibration scale and offset in engineering units (bar, °C).
5. First-order IIR filter (alpha 0.25); the first accepted window seeds it.

The sender data is in `bosch_0261230482.h`, the board's divider and pull-up in `analog_front_end.h` (circuit in [hardware.md](hardware.md)). The oil panel maps bar × 10 and °C onto the gauge scales (0 to 60 and 0 to 120) with a clamp. The unit settings are not used by the sensors (Q-03).

## Settings

- `Settings` is one typed struct with defaults. `setting_options` lists the allowed values per field; anything else is invalid on load and replaced by the default (`[T] Invalid stored setting replaced by default`).
- `SettingsStore` reads and writes through `KeyValueStore`, keeping the existing NVS layout: namespace `cfg_<section>` cut to 15 characters (`cfg_system`, `cfg_oil_pressur`, `cfg_oil_tempera`, `cfg_button_sens`, `cfg_splash_pane`, `cfg_style_manag` for brightness; keys and types in [config.md](config.md)), the original key names and types. `cfg_meta/schema` records the migration level. Migration 1 resets the previously dead settings (Q-15, Q-16).
- `SettingsStore::Save()` writes only the fields that differ from what the store holds (what `Load()` returned or the last successful save), so the Config menu's save after each choice costs one NVS write instead of one per setting. A field whose write failed is written again by the next save; the schema marker is written only until it is recorded. (The IDF NVS source is not part of the toolchain package here, so whether it skips an unchanged value itself was not confirmed; the store does not rely on it.)
- `hal::NvsStore` implements `KeyValueStore` over Arduino `Preferences`: each call opens and closes its namespace, so nothing stays open, and a read of another type than was written fails (int as i32, bool as u8, float as a 4 byte blob, string as str). `NvsStore::Begin()` runs `nvs_flash_init()` and erases the partition only on `ESP_ERR_NVS_NO_FREE_PAGES` or `ESP_ERR_NVS_NEW_VERSION_FOUND`. `SettingsService::Begin()` turns an erase into a `Storage was erased` warning and a failed init into a `NvsUnavailable` warning (Q-20); the device then runs on defaults and every save fails. The test double is `core::InMemoryKeyValueStore` (host tests).
- `SettingsService` (app) owns the store and the current `Settings`, saves on change and exposes a `Revision()`; `App` applies a revision change to the backlight, the button debounce, the oil sensors, and the oil panel and splash (through `ScreenManager::ApplySettings()`). `Revision()` starts at 1 after `Begin()`. `Update()` ignores an unchanged value; for a changed one the new settings stay in effect and the revision is bumped even when the save fails (a `NvsWriteFailed` warning is reported, and the change is lost on reboot).
- `SETTINGS_MENU` is an `inline constexpr` table of sections and fields. `core::ConfigMenu` (pure, host-tested) holds the menu state: the level (`MenuNavigator`), the rows of each level, the highlighted row and what a long press does (`MenuAction`); `ConfigPanel` only draws it, logs the `[T]` lines and writes the value the action asks for. See [config.md](config.md).

## Errors

`core::ErrorLog` is a bounded list (10 entries) of `ErrorInfo`: level (`Warning`, `Error`, `Critical`), `Fault` code, source (string literal), message (127 characters), timestamp, a `serial` (unique per report, never 0) and when it first showed (`shown_at`).

- Time is passed in, so the log has no clock.
- When full, the least important entry (lowest severity, then oldest) is dropped, the new one included. A warning is rejected by a log full of errors.
- An entry expires by level from the moment it first shows, not from when it was reported (`MarkShown(serial, now)`, called by `ScreenManager::Apply()`): a warning after 3 s, an error after 5 s, a critical entry never (Q-56). An entry that has not shown yet does not expire. `Expire(now)` runs every pass; `Report()` expires nothing. `RemoveSerial()` removes one entry at any level, which is what a press does (Q-57). `Top()` is the entry to show: the most severe, then the oldest.
- `Revision()` changes with the contents, so `ErrorView` redraws only when needed.
- Any entry, a warning included, is an error notification, shown after the splash. `ErrorPanel` reads the log directly and shows `Top()` with the hint `short: next, long: all`. A short press removes the shown entry with `RemoveSerial()` (a critical entry too) and the next notification or the screen shows; a long press clears the log and dismisses every notification. `ErrorView::Show()` redraws only when the log revision or the shown index changed. When the log empties by expiry while the panel is shown, the navigator shows the next notification or the screen on that pass (and cancels a press in progress).
- Who reports what:

| Reporter | Level | Fault | Source | Through |
|---|---|---|---|---|
| `SettingsService::Begin()`, NVS erased | Warning | `Unclassified` | `Settings` | `ReportError` |
| `SettingsService::Begin()`, NVS unusable | Warning | `NvsUnavailable` | `Settings` | `ReportError` |
| `SettingsService::Update()`, save failed | Warning | `NvsWriteFailed` | `Settings` | `ReportError` |
| `App::Begin()`, after a panic or watchdog reset | Warning | `UnexpectedReset` | `Reset` | `ErrorLog::Report()` |
| `OilPressureSensor`, `OilTemperatureSensor`, implausible window | Warning | `SensorImplausible` | `Pressure sensor`, `Temperature sensor` | `ErrorLog::Report()` |
| Debug error button (`CLARITY_DEBUG`) | Warning, Error, Critical | `Unclassified` | `DebugTest` | `ReportError` |
| `test_inject` (`CLARITY_TEST_INJECT_ERROR`) | Error | `Unclassified` | `TestInject` | `ReportError` |
| `App::Begin()`, display init failed | Critical | `Unclassified` | `App` | `ReportError` (the fatal path, never shown) |
- `ReportError(log, level, [fault,] source, message)` (in `utilities/error_report.h`) reports into the log and prints `log_e` and `[T] Error reported: <WARNING|ERROR|CRITICAL>`; without a `fault` it reports `Unclassified`. `ErrorLog::Report()` called directly prints neither line, so sensor and reset warnings have no `[T]` line. `DebugTest` is only the default of `ErrorInfo::fault` and is used by tests. The `Fault` code is for diagnostics; nothing branches on it.
- Do not wrap `setup()` or `loop()` in try/catch: Arduino's crash reporting over serial depends on it. The task watchdog covers a hung `Tick()`.

## Logging and the test contract

- `log_e/w/i/d/v` are the Arduino core's, controlled by `CORE_DEBUG_LEVEL`.
- `log_t(fmt, ...)` prints `[T] <message>` regardless of `CORE_DEBUG_LEVEL`. It exists only with `TEST_LOGS` (the `test-wokwi*` and `debug-local` envs) and is `((void)0)` otherwise. It formats into a 256 byte buffer (longer lines are cut) and suppresses an immediate repeat of the same line (every 25th repeat is printed with its count, and a total when a different line follows).
- `[T]` lines are short events, one per happening, in the form `Area: what happened` (`Button: long`, `Override: key present`, `Override cleared: lock`, `Restore: OemOilPanel`, `Panel loaded: KeyPanel`, `Lights: on`, `Theme applied: Night`). A line that is only a step of another one is not printed. The constants in `test_events.h` are named after their text. A line repeated back to back is suppressed by `log_t`, so a scenario must not wait for the same line twice in a row without something else printed between.
- Every `[T]` format is an `inline constexpr char` in `include/utilities/test_events.h` (grouped App, Button and navigation, Config panel, Error panel, Sensors) and `log_t` takes only one of them. [test.md](test.md) lists every line with its emitter and the scenario parts that wait for it. The Wokwi scenarios wait for these lines, so they are an interface: change a string and its scenario in the same commit.
- `tools/check_test_events.py` (CI `lint` job) fails if a scenario waits for a string no constant can print, if `log_t` gets a literal or unknown constant, or if a constant is unused.
- No hot-path `log_v`. Debug builds (`CLARITY_DEBUG`) log the heap budget (free, minimum free, largest block) at boot and every 60 s, and the worst `Tick()` (work only, not the sleep) once it passes 20 ms. LVGL's own log (debug builds only, warning level and above) goes through `log_e/w/i`.
- Boot also logs `Clarity <version> (<type> build)` (type `wokwi` when `WOKWI_EMULATOR` is defined, else `debug` with `CLARITY_DEBUG`, else `release`); the version is generated from `git describe` by `tools/version.py` and shown under About in Config.

## Display

`DisplayDriver` (`src/hal`, derives `lgfx::LGFX_Device`) configures the GC9A01 on SPI2 (3-wire, 80 MHz write, DMA) and the PWM backlight (GPIO 3, 44.1 kHz). `Begin()` allocates two partial-render buffers of 240 × 60 RGB565 (28,800 B each, 57,600 B) with `heap_caps_malloc(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`, calls `lv_init`, makes LVGL read time from `millis()` (no `lv_tick_inc`), and creates the LVGL display with a flush callback that byte-swaps and pushes by DMA. `SetBrightness(percent)` maps 0 to 100 % to PWM 0 to `BACKLIGHT_FULL_PWM` (100 of 255, Q-15). The `INVERT` flag (the `release` and `debug-upload` envs, for the real Waveshare module) sets panel colour inversion; `WOKWI_EMULATOR` sends a Memory Access Control command that mirrors the image and swaps to BGR for the simulator's ILI9341. `IsReady()` is true once `screen_` exists.

## Memory and build

LVGL uses the C heap (`LV_STDLIB_CLIB`); there is no fixed pool. Only the widgets, fonts and features in use are enabled in `include/lv_conf.h`. NULL, malloc and style asserts are always on; object-existence and heap-integrity asserts only with `CLARITY_DEBUG` (which is why a use-after-delete shows in the debug-based Wokwi envs). Icons are `LV_COLOR_FORMAT_A8`, generated by `tools/convert_icons.py` from `tools/icons/*.png` into `src/icons/*.c`. `partitions.csv` is NVS plus a single factory app partition (no OTA, Q-13). Size: the CI `build` job prints it for every env (`pio run -e <env> -t size` locally). Toolchain and library pins: Q-11 in [decisions.md](decisions.md). `build_src_flags` turn on `-Wall -Wextra -Wshadow -Wformat=2` and more for project sources only (not libraries), and `pre:tools/version.py` defines `CLARITY_VERSION`. `lib/core` is a PlatformIO library (`lib/core/library.json`, `-std=gnu++17`) with its own `core::API_VERSION`. Environments, flags and CI are in [test.md](test.md).
