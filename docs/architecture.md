# Architecture

How the firmware is put together. For what it does, see [requirements.md](requirements.md); for why decisions went the way they did, see [decisions.md](decisions.md).

## Principles

- **Functional core, imperative shell.** Decisions (which panel, which theme, which button event, which sensor value) are pure functions or small state machines over plain values and a time argument. Only the shell touches GPIO, ADC, NVS and LVGL.
- **Explicit composition.** `App` builds one object graph and passes dependencies by reference. No globals, no factories, no singletons.
- **One owner per resource.** `App` owns everything long-lived. `Panel` owns its LVGL screen. `ScreenManager` owns the panels.
- **One transition point.** Only `ScreenManager::Apply()` changes the active screen. Panels return an intent; they never switch screens.
- **No heap churn in steady state.** Long-lived objects are built once and LVGL objects are created on panel `Enter()`. Frame code does not allocate.
- **Interfaces only at real seams.** The only interface in `lib/core` is `KeyValueStore` (NVS in firmware, in memory in tests).
- **One thread.** `setup()`, `Tick()` and LVGL all run on the Arduino loop task. There is no mutex. Anything from another task must go through a queue that `Tick()` drains.

## Layers

```mermaid
flowchart TB
    subgraph app["src/app (composition root)"]
        App
        Inputs
        SettingsService
    end
    subgraph ui["src/ui, src/panels (LVGL)"]
        ScreenManager --> Panels
        Panels --> Widgets["Gauge, IconView, MenuWheel, ErrorView"]
        Panels --> Theme
    end
    subgraph hal["src/hal (Arduino, IDF, LovyanGFX)"]
        BoardIo["BoardIo (GPIO, ADC, backlight)"]
        NvsStore["NvsStore"]
        DisplayDriver
    end
    subgraph core["lib/core (pure C++, host-tested)"]
        InputSampler["InputSampler, DebouncedInput, ButtonFsm"]
        DisplayPolicy["ResolveDisplay, EffectiveTheme"]
        AnalogChannel["AnalogChannel, transfers"]
        Settings["Settings, SettingsStore, SettingsMenu, MenuNavigator"]
        ErrorLog
        KeyValueStore
    end
    App --> ui
    App --> hal
    App --> core
    ui --> core
    hal --> core
    NvsStore -. implements .-> KeyValueStore
```

| Layer | Path | May include | Must not include |
|---|---|---|---|
| core | `lib/core` | C++ standard library | Arduino, LVGL, FreeRTOS, ESP-IDF |
| hal | `src/hal` | core, Arduino, IDF, LovyanGFX | LVGL (except `DisplayDriver`), ui |
| ui | `src/ui`, `src/panels`, `src/sensors` | core, LVGL | hal pins, Arduino I/O |
| app | `src/app`, `src/main.cpp` | everything | |

`tools/check_layering.sh` fails CI if `lib/core` includes a platform header. Everything in `src` and `include` is in `namespace clarity`; `lib/core` is `clarity::core`.

Headers: `lib/core/include/clarity/core/`, and `include/` for firmware code (`include/panels`, `include/ui`, `include/app`, `include/utilities`, `include/definitions`). `lib/core` is compiled for both the firmware and the `native` test environment.

## Runtime

`main.cpp` constructs `std::optional<clarity::App>` in `setup()`, calls `Begin()` and on failure `EnterFatalState()`; `loop()` calls `Tick()`.

Construction order in `App`: `ErrorLog`, `BoardIo`, `DisplayDriver`, `SettingsService`, `Inputs`, `Theme`, `ScreenManager`. Constructors only wire references. `Begin()` does the work, LVGL first:

1. Log the reset reason; count unexpected resets (panic, watchdog) in RTC memory (H-03); enable the loop watchdog (H-02).
2. `DisplayDriver::Begin()` (`lv_init`, panel, buffers). Failure is fatal.
3. `BoardIo::Begin()` (ADC resolution and attenuation).
4. `SettingsService::Begin()`: NVS, load, migrate.
5. `[T] System ready`. A warning is queued after an unexpected reset.
6. Theme starts on Day, settings go to their consumers, `Inputs::Begin()` seeds every input from its first read.
7. `ScreenManager::Begin()` picks the first panel from those inputs.

One `Tick()`:

```mermaid
sequenceDiagram
    participant L as loop
    participant I as Inputs
    participant S as ScreenManager
    participant P as Panel
    participant E as ErrorLog
    L->>I: Sample(now)
    L->>S: OnButton(event)
    S->>P: OnButton(event)
    P-->>S: NavIntent (kept)
    L->>E: Expire(now)
    L->>S: Apply(vehicle, errors active)
    Note over S: at most one transition, then theme
    L->>S: Update(now)
    S->>P: Update(now)
    L->>L: lv_timer_handler() (the only call)
    L->>L: delay(1..10 ms)
```

The debug error button, injected test errors and settings changes (a revision counter on `SettingsService`) are handled in the same pass, before `Apply()`.

### Fatal state (H-01)

If `Begin()` fails, `EnterFatalState()` shows a minimal LVGL fault screen (`System fault F<code>`) when the display came up. `Tick()` then does nothing but wait and restart after 10 s. A counter in RTC memory stops the restarts after 3 consecutive failed starts; a power cycle resets it.

## Input and display decisions (lib/core)

- `DebouncedInput` is a stable-for-N-ms filter. `InputSampler` holds one per line (vehicle lines 30 ms, button 20/50/100 ms from settings) and a `ButtonFsm`.
- `ButtonFsm` turns the debounced level into `Short` (release after at least 50 ms and before the long-press time) or `Long` (fires while held, once, at the long-press time).
- The debug error line (GPIO 34) has no pull; it counts as an edge after 3 consecutive high samples, and a line already high at boot is not an edge.
- `ResolveDisplay(inputs, errors_active)` returns the override that should be shown: errors, then key present, key not present, lock, otherwise none.
- `EffectiveTheme(request, inputs)` returns Error while the error panel is requested, otherwise Night when the lights line is on and Day when it is off. No state, no saved preference (Q-05).

## Screens

`ScreenManager` owns six long-lived panels: `SplashPanel`, `OemOilPanel`, `KeyPanel`, `LockPanel`, `ErrorPanel`, `ConfigPanel` (`PanelId`: Splash, Oil, Config, Error, Key, Lock).

- `Panel` base: `Enter(theme)` creates the screen, calls `Build()` and loads it; `Exit()` deletes the screen and everything on it. Only `Exit()` deletes LVGL objects. Panels own no `lv_timer`; time-based work lives in `Update(now)`.
- Swap order: the next panel is entered (loading its screen) before the previous one is exited, so the active screen is never the one being deleted.
- A panel's `OnButton()` returns a `NavIntent` (`None`, `OpenConfig`, `ExitConfig`, `ClearErrors`). `ScreenManager` applies it on the next `Apply()`.
- `Apply()` compares `ResolveDisplay()` with what is shown and performs at most one transition: an override load, or restoration (the override still active, else the user panel, no splash).
- The splash reports `Finished()`; overrides wait for it (Q-06). Config is modal over the user panel, so Exit and restoration both return to the user panel.
- While the error panel is shown, key and lock changes are tracked and acted on when it is left.
- A key state change reloads the key panel in place (recolour). The theme is applied every pass.

Widgets (`Gauge`, `IconView`, `MenuWheel`, `ErrorView`) hold non-owning `lv_obj_t` pointers valid from `Build()` until `Exit()`. Animations use an object of the panel's tree as their var, so LVGL removes them when the tree is deleted. `Theme` holds the three palettes (Day, Night, Error) and the shared `lv_style_t` objects.

## Sensing

`OilPressureSensor` and `OilTemperatureSensor` each wrap a `core::AnalogChannel`:

1. `BoardIo::AnalogReadMilliVolts()` (eFuse-calibrated).
2. Window average over the sample period (per-sensor setting), then an IIR filter.
3. Plausibility limits on the window mean; outside them one `SensorImplausible` warning per episode, and the last good value is held.
4. Transfer function (`LinearTransfer` for pressure, a `TableTransfer` built from the NTC datasheet for temperature), then calibration offset and scale in engineering units (bar, °C).

The sender data is in `bosch_0261230482.h`, the board's divider and pull-up in `analog_front_end.h` (circuit in [hardware.md](hardware.md)). The oil panel maps bar × 10 and °C onto the gauge scales (0 to 60 and 0 to 120) with a clamp. The unit settings are not used by the sensors (Q-03).

## Settings

- `Settings` is one typed struct with defaults. `setting_options` lists the allowed values per field; anything else is invalid on load and replaced by the default (`[T] Invalid stored setting replaced by default`).
- `SettingsStore` reads and writes through `KeyValueStore`, keeping the existing NVS layout: namespace `cfg_<section>` (15 characters at most), the original key names and types. `cfg_meta/schema` records the migration level. Migration 1 resets the previously dead settings (Q-15, Q-16).
- `SettingsService` (app) owns the store and the current `Settings`, saves on change and exposes a `Revision()`; `App` applies a revision change to the backlight, the button debounce and the oil panel.
- `SETTINGS_MENU` is a static `constexpr` table of sections and fields. `MenuNavigator` (pure) holds the menu position; `ConfigPanel` only draws it. See [config.md](config.md).

## Errors

`core::ErrorLog` is a bounded list (10 entries) of `ErrorInfo`: level (`Warning`, `Error`, `Critical`), `Fault` code, source (string literal), message (127 characters), timestamp and `acknowledged`.

- Time is passed in, so the log has no clock.
- When full, the least important entry (lowest severity, then oldest) is dropped, the new one included. A warning is rejected by a log full of errors.
- Warnings expire after 10 s (`Expire(now)` runs every pass). `DismissAt()` removes a warning or error and only marks a critical error acknowledged; it stays until `Clear()`.
- `Revision()` changes with the contents, so `ErrorView` redraws only when needed.
- Any entry makes `ResolveDisplay()` ask for the error panel (after the splash). Short press views and removes the current entry; the last one clears the log and restores. Long press clears all.
- Reporters: `ReportError(log, level, source, message)` for unclassified faults (logs `[T] Error reported: <LEVEL>`), and `ErrorLog::Report()` with a `Fault` code (`NvsWriteFailed`, `SensorImplausible`, `UnexpectedReset`, `DebugTest`).
- Do not wrap `setup()` or `loop()` in try/catch: Arduino's crash reporting over serial depends on it. The task watchdog covers a hung `Tick()`.

## Logging and the test contract

- `log_e/w/i/d/v` are the Arduino core's, controlled by `CORE_DEBUG_LEVEL`.
- `log_t(fmt, ...)` prints `[T] <message>` regardless of `CORE_DEBUG_LEVEL`. It exists only with `TEST_LOGS` (the `test-wokwi*` and `debug-local` envs) and is `((void)0)` otherwise. It suppresses an immediate repeat of the same line.
- Every `[T]` format is an `inline constexpr char` in `include/utilities/test_events.h` and `log_t` takes only one of them. The Wokwi scenarios wait for these lines, so they are an interface: change a string and its scenario in the same commit.
- `tools/check_test_events.py` (CI `lint` job) fails if a scenario waits for a string no constant can print, if `log_t` gets a literal or unknown constant, or if a constant is unused.
- No hot-path `log_v`. Debug builds log the heap budget at boot and every 60 s, and the worst `Tick()` once it passes 20 ms.
- Boot also logs `Clarity <version> (<type> build)`; the version is generated from `git describe` by `tools/version.py` and shown under About in Config.

## Memory and build

LVGL uses the C heap (`LV_STDLIB_CLIB`); there is no fixed pool. Only the widgets, fonts and features in use are enabled in `include/lv_conf.h`. Icons are `LV_COLOR_FORMAT_A8`, generated by `tools/convert_icons.py` from `tools/icons/*.png` into `src/icons/*.c`. `partitions.csv` is NVS plus a single factory app partition (no OTA, Q-13). Size reference: [baseline/size.md](baseline/size.md). Toolchain and library pins: Q-11 in [decisions.md](decisions.md).
