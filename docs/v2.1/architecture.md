# v2.1 architecture

> **Out of date.** Written before the product reviews of 2026-12-07 and 2026-12-08. It does not yet cover screens and notifications as the two display concepts (Q-46), Config as a screen (Q-43), view and active mode and the mode ring (Q-44), dismissed overrides (Q-45), the mount confirmation, the oil alarms or the timing screens, and still describes the return timer, which was dropped (Q-26), and the Default Panel setting, which was removed. It is revised in V-00; [requirements.md](requirements.md), [screens.md](screens.md) and [decisions.md](decisions.md) are current.

How the two mounts, the screen rotation and the session metrics fit into the v2 code. Read [../architecture.md](../architecture.md) first: every v2 principle holds (functional core and imperative shell, explicit composition, one owner per resource, one transition point, no heap churn in steady state, one thread). This page describes only what is new or changes.

Rules marked with a `Q-` ID follow the recommended option in [decisions.md](decisions.md) and change if the decision does.

## Overview

```mermaid
flowchart TB
    subgraph core["lib/core (new pieces bold)"]
        Profile["**Mount, Profile** (profile.h)"]
        ScreenSet["**ScreenMask, ScreenSet** (screen_set.h)"]
        ReturnTimer["**ReturnTimer** (return_timer.h)"]
        Session["**EngineDetector, SessionTracker** (session.h)"]
        Navigator["Navigator (+ profile mask, NextScreen, ReturnHome)"]
        Settings["Settings, SettingsStore, SettingsMenu, ConfigMenu (+ mount filter)"]
    end
    subgraph app["src/app"]
        App["App (running mount, restart, session, return timer)"]
    end
    subgraph ui["src/ui, src/panels"]
        ScreenManager["ScreenManager (+ 5 screen panels)"]
        ScreenPanel["**ScreenPanel** base"]
        New["**ReadoutPanel, PressurePanel, TemperaturePanel, WarmUpPanel, SessionPanel**"]
        Oil["OemOilPanel (short press: NextScreen)"]
    end
    App --> Profile
    App --> Session
    App --> ReturnTimer
    App --> ScreenManager
    ScreenManager --> Navigator
    Navigator --> Profile
    Navigator --> ScreenSet
    ScreenManager --> New
    New --> ScreenPanel
    Oil --> ScreenPanel
    Settings --> Profile
```

Three ideas carry the whole change:

1. **The mount is fixed for the life of a boot.** `App` reads it once and hands the matching `Profile` to everything that cares. Nothing reacts to the mount setting changing at run time except `App`, which restarts (Q-23). There are no states where the old and the new mount are mixed.
2. **The profile filters inputs; the navigator logic stays as it is.** In the Dash mount the key and lock lines are cleared before the navigator sees them. Every v2 rule then holds unchanged and simply never fires. The tested v2 navigator paths are not forked.
3. **"User panel" becomes "user screen".** v2 already has one user panel that Config exit and restoration return to. v2.1 lets a short press move it along the rotation. Restoration, Config modality and the splash target work unchanged.

## Mount and profile

`lib/core/include/clarity/core/profile.h`, pure, `constexpr`:

```cpp
enum class Mount : uint8_t
{
    Cluster,
    Dash
};

/// What follows from a mount. Fixed data: nothing here is a user preference.
struct Profile
{
    Mount mount;
    bool key_lock_overrides;  ///< the key and lock lines take over the screen (Q-24)
    ScreenMask allowed;       ///< screens this mount may show
    ScreenMask always_on;     ///< screens that cannot be disabled (Cluster: Oil)
    ScreenMask default_on;    ///< enabled when nothing is stored
    bool default_panel_used;  ///< the Default Panel setting applies (Q-27)
    bool return_home;         ///< Return to Oil applies (Q-26)
};

inline constexpr Profile CLUSTER_PROFILE{Mount::Cluster, true,  ALL_SCREENS, SCREEN_OIL, SCREEN_OIL, true,  true};
inline constexpr Profile DASH_PROFILE   {Mount::Dash,    false, ALL_SCREENS, 0,          DASH_DEFAULT, false, false};

constexpr const Profile &ProfileFor(Mount mount) noexcept;

/// Clears the lines the profile does not act on. The navigator only ever sees the result
constexpr VehicleInputs ApplyProfile(VehicleInputs in, const Profile &profile) noexcept
{
    if (!profile.key_lock_overrides)
    {
        in.key_present = false;
        in.key_not_present = false;
        in.lock = false;
    }
    return in;
}
```

The profile is data, so a third mount later (for example a pod with a larger display) is one more `constexpr` row, not new branches.

`Mount` lives in `profile.h` and `Settings` includes it. `ToString(Mount)` joins the others in `types.h` for the `[T] Mount: %s` line.

## Screens and the rotation

`lib/core/include/clarity/core/screen_set.h`, pure, `constexpr`, host-tested (`test_screen_set`):

```cpp
using ScreenMask = uint8_t;

/// Rotation order (Q-25). Bit i of a mask is SCREEN_ORDER[i]
inline constexpr PanelId SCREEN_ORDER[] = {PanelId::Oil,         PanelId::Readout, PanelId::Pressure,
                                           PanelId::Temperature, PanelId::WarmUp,  PanelId::Session};

constexpr ScreenMask BitOf(PanelId panel) noexcept;          ///< 0 for a panel that is not a screen
constexpr bool IsScreen(PanelId panel) noexcept;

/// The mask the device runs with: the stored mask limited to what the profile allows, plus the always-on screens.
/// An empty result falls back to the profile's default (it cannot be empty after that)
constexpr ScreenMask Effective(ScreenMask stored, const Profile &profile) noexcept;

constexpr PanelId First(ScreenMask mask) noexcept;            ///< first enabled in rotation order
constexpr PanelId Next(ScreenMask mask, PanelId current) noexcept; ///< next enabled after current, wrapping;
                                                              ///< First() if current is not enabled
constexpr size_t Count(ScreenMask mask) noexcept;
```

`PanelId` gains `Readout`, `Pressure`, `Temperature`, `WarmUp` and `Session`, appended after `Lock` so the existing values do not move. `ToString(PanelId)` and `panel_names` gain their names (`ReadoutPanel`, `PressurePanel`, `TemperaturePanel`, `WarmUpPanel`, `SessionPanel`).

`SettingsStore` stores the masks by bit, so the bit of a screen must never change once released: `static_assert` the order in `screen_set.h`.

## Navigator

The changes are additive. Every existing test in `test_navigator` must pass unchanged with `CLUSTER_PROFILE` and a mask of `SCREEN_OIL`.

### Begin

```cpp
NavStep Begin(const VehicleInputs &vehicle, const Profile &profile, ScreenMask screens,
              PanelId start_panel, bool show_splash) noexcept;
```

- Keeps a copy of the profile and the mask.
- `vehicle` goes through `ApplyProfile()` first, in `Begin()` and in every `Step()`. Everything after it is v2 code.
- `start_panel` is chosen by the caller: Cluster passes the Default Panel setting (Oil or Config), Dash passes `First(mask)`. The user screen is `start_panel` when it is a screen, else `First(mask)` (Config as Default Panel: the user screen behind Config is Oil, as in v2).

### New intents

`NavIntent` gains two values:

| Intent | From | Navigator does |
|---|---|---|
| `NextScreen` | A screen panel, short press | Only if the user screen is on screen and `Count(mask) > 1`: user screen becomes `Next(mask, user)`, event `ScreenNext`, request and load it. Otherwise nothing (so a single-screen rotation behaves exactly as the v2 Oil panel: no event, no reload) |
| `ReturnHome` | `App`, from the `ReturnTimer` | Only if the user screen is on screen and is not `First(mask)`: user screen becomes `First(mask)`, event `ScreenAutoReturn`, load. Otherwise nothing |

In the `Step()` switch they sit with the other intents, so the order of requests in one pass stays: splash target, intent, vehicle lines, errors. An override or an error in the same pass still wins.

### Mask changes

```cpp
void SetScreens(ScreenMask screens) noexcept;
```

Called by `ScreenManager::ApplySettings()` with `Effective(stored, profile)`. If the user screen is no longer enabled, it becomes `First(mask)`; no load happens here. A change normally comes from Config, which is modal, so the new user screen shows on Config exit (requirement 3.5).

### Events

`NavEventKind` gains `ScreenNext` and `ScreenAutoReturn`; `ScreenManager::Handle()` turns them into `[T] Screen: next` and `[T] Screen: auto return`. `NavStep::MAX_EVENTS` (32) has room: a pass adds at most one of them.

### What does not change

Override priority, deactivation and re-activation, restoration, the error panel's memory of the lines, the splash deferral (Q-06), the theme (Q-05). In the Dash mount the override branches are unreachable because their inputs are always false.

## Return timer (Cluster)

`lib/core/include/clarity/core/return_timer.h`, pure, host-tested (`test_return_timer`):

```cpp
class ReturnTimer
{
  public:
    /// Every pass, before Apply(). True once when the shown screen has been an extra screen for `return_ms`
    /// with no press. `shown` is the panel on screen, `home` is First(mask)
    bool Due(uint32_t now, PanelId shown, PanelId home, bool pressed, uint32_t return_ms) noexcept;
};
```

- Restarts when a button event arrives or when `shown` changes (so the count starts when an extra screen appears, also after Config, an override or the error panel).
- Never due when `return_ms` is 0 (Off), when `shown` is not a screen, or when `shown == home`.
- `App` owns it, calls `Due()` with the profile's `return_home` gate, and on true calls `ScreenManager::RequestReturnHome()`, which hands `ReturnHome` to the navigator. Time stays out of the navigator.
- `millis()` wraps after 49 days; use unsigned differences, as v2 does.

## Screen panels

A new base class `ScreenPanel : Panel` (`include/ui/screen_panel.h`) for every screen, including `OemOilPanel`:

- `OnButton()`: short returns `NextScreen`, long returns `OpenConfig` (Q-28). `OemOilPanel` changes from `None` to `NextScreen` on a short press; the navigator ignores it with one screen, so v2 behaviour is kept.
- `SetData(const OilReadings &, const SessionSnapshot &)`: a copy per pass, as `OemOilPanel::SetReadings()` today.
- `ApplySettings(const Settings &)`: a copy, applied on the next `Update()` (units, dead-bands, Warm At).
- Theme change detection in `Update()` (the `last_theme_` pattern of `OemOilPanel`).

New panels in `src/panels` with headers in `include/panels`: `ReadoutPanel`, `PressurePanel`, `TemperaturePanel`, `WarmUpPanel`, `SessionPanel`. Layouts in [screens.md](screens.md).

Widgets:

| Widget | Status | Used by |
|---|---|---|
| `Gauge` | v2; may need tick labels and a larger arc (new `GaugeSpec`s `PRESSURE_FULL_GAUGE`, `TEMPERATURE_FULL_GAUGE` in `ui/gauge_specs.h`) | Oil, Pressure, Temperature |
| `ValueLabel` (new, `src/ui`) | Formats a value with its unit, redraws only when the text changes, applies danger colour | Readout, Pressure, Temperature, Session |
| `lv_arc` | LVGL; `LV_USE_ARC` is 0 in `lv_conf.h` today, so enable it (a few KB), or draw the progress as an `lv_scale` section, which is already on | Warm-up |

Number formatting is pure and goes in `lib/core` (`format.h`, `test_format`): `FormatPressure(bar, unit, buf)`, `FormatTemperature(c, unit, buf)`, `FormatDuration(ms, buf)` into a caller's fixed buffer with `snprintf`, no `std::string`, so the frame path does not allocate.

## ScreenManager

- Owns the five new panels as long-lived members, like the v2 six. Each costs a few pointers until `Enter()` builds its LVGL tree; only the shown panel has a tree, so RAM stays flat.
- `Begin(vehicle, profile, mask, start_panel)` passes them to the navigator.
- `Update(now, readings, session)` copies the data into every screen panel (a few dozen bytes each, so a panel entered later starts from current values), then calls `Update(now)` on the shown panel only.
- `ApplySettings()` passes settings to every screen panel and `SetScreens(Effective(...))` to the navigator, picking the mask of the running mount (`cluster_screens` or `dash_screens`).
- `RequestReturnHome()` forwards `ReturnHome` to `Navigator::OnIntent()`.
- `PanelFor()` gains the new ids.

## Metrics

`lib/core/include/clarity/core/session.h`, pure, host-tested (`test_session`). No LVGL, no clock: time is passed in.

```cpp
/// Engine running from oil pressure, with hysteresis (Q-29)
class EngineDetector
{
  public:
    /// Returns the change this pass: None, Started or Stopped
    EngineChange Update(uint32_t now, bool has_pressure, float pressure_bar) noexcept;
    bool Running() const noexcept;
};

enum class SessionState : uint8_t { None, Running, Stopped };

/// Everything the screens show about the current or last engine run. Plain values, copied each pass
struct SessionSnapshot
{
    SessionState state = SessionState::None;
    uint32_t run_ms = 0;            ///< since engine start; frozen when stopped
    bool has_extremes = false;      ///< set once the settle time has passed
    float pressure_min_bar = 0.f, pressure_max_bar = 0.f;
    float temperature_min_c = 0.f, temperature_max_c = 0.f;
    bool has_start_temperature = false;
    float start_temperature_c = 0.f;
    bool warm = false;
    uint32_t warm_ms = 0;           ///< time from start to warm, valid when warm
};

/// Sessions (Q-30) and warm-up (Q-31)
class SessionTracker
{
  public:
    /// Every pass. Returns what happened, for the shell to log
    SessionEvents Update(uint32_t now, const OilReadings &readings, float warm_at_c) noexcept;
    const SessionSnapshot &Snapshot() const noexcept;
};
```

Constants (`ENGINE_START_BAR` 0.3, `ENGINE_START_MS` 2000, `ENGINE_STOP_BAR` 0.2, `ENGINE_STOP_MS` 5000, `SESSION_SETTLE_MS` 10000) are in `session.h`, to be checked on the bench.

`App` owns one `SessionTracker`, updates it every pass right after `OilSensors::Update()` (so on every panel, like the sensors, Q-21), logs `[T] Engine: running`, `[T] Engine: stopped` and `[T] Warm-up: reached` from the returned events, and passes `Snapshot()` to `ScreenManager::Update()`. Fixed-size state, no allocation.

Units are applied only when formatting for display (Q-33). The tracker works in bar and °C.

## Settings

### Fields

`Settings` gains:

| Field | Type | Default | Options (`setting_options`) |
|---|---|---|---|
| `mount` | `Mount` | `Cluster` | `MOUNTS` {Cluster, Dash} |
| `cluster_screens` | `ScreenMask` | `SCREEN_OIL` | any mask; validated with `Effective()` |
| `dash_screens` | `ScreenMask` | `DASH_DEFAULT` | same |
| `return_s` | `uint8_t` | 30 | `RETURN_S` {0, 10, 30, 60}; 0 is Off |
| `warm_at_c` | `uint8_t` | 80 | `WARM_AT_C` {60, 70, 80, 90} |
| `night_brightness_pct` | `uint8_t` | 100 | `BRIGHTNESS_PCT` (optional, Q-35) |

All join `operator==`.

### NVS

| Namespace | Key | Type | Notes |
|---|---|---|---|
| `cfg_system` | `mount` | string, `Cluster` or `Dash` | String like `default_panel`, readable in a dump |
| `cfg_screens` (new) | `cluster` | int | Cluster mask |
| | `dash` | int | Dash mask |
| | `return_s` | int | |
| `cfg_oil_tempera` | `warm_c` | int | |
| `cfg_style_manag` | `night_bright` | int | Optional, Q-35 |

- All names fit the 15 character limit; extend the `static_assert`s.
- No migration and no schema change: every new key is missing on a v2 device and so takes its default, which is v2 behaviour. `CURRENT_SCHEMA` stays 1.
- An invalid stored value (an unknown mount string, a mask with bits outside the profile, an option not in the list) is replaced by the default and logs `[T] Invalid stored setting replaced by default`, as in v2. For the masks, "invalid" is `stored & ~ALL_SCREENS != 0`; an empty Dash mask is also invalid.

### Menu

`SettingField` and `SettingSection` each gain a mount filter, and fields gain an optional refusal check:

```cpp
inline constexpr uint8_t FOR_CLUSTER = 1, FOR_DASH = 2, FOR_BOTH = 3;

struct SettingField
{
    ...                                   // v2 members unchanged
    uint8_t mounts = FOR_BOTH;
    bool (*allowed)(const Settings &, size_t) = nullptr; ///< false refuses the choice (with a log line)
};
struct SettingSection { ...; uint8_t mounts = FOR_BOTH; };
```

- The screen toggles are fields over one bit of a mask: a small template `ScreenToggle<MaskMember, Bit>` next to the existing `Field<Binding>`. `allowed` on the Dash toggles refuses clearing the last bit; `ConfigPanel` logs `[T] Screens: last screen kept` and leaves the value.
- The Oil toggle is `FOR_DASH` (in Cluster it is always on). Default Panel and Return to Oil are `FOR_CLUSTER`.
- `ConfigMenu` takes the running mount in its constructor and skips rows and sections that do not match. `MenuRow::index` stays the index into the static table, so `Activate()` is unchanged. `SETTINGS_MENU` stays a `constexpr` table (Q-14 holds).
- About gains `Mount: <running mount>`; `MenuText` gains its label.
- The Mount field is an ordinary option list; what makes it special happens in `App` (below).

## Boot and mount change

```mermaid
sequenceDiagram
    participant A as App
    participant S as SettingsService
    participant M as ScreenManager
    participant C as ConfigPanel
    A->>S: Begin() (load)
    A->>A: running_mount_ = settings.mount, profile_ = ProfileFor()
    A->>A: [T] Mount: <name>
    A->>M: Begin(vehicle, profile, Effective(mask), start panel)
    Note over C: later, in Config, System, Mount, Dash
    C->>S: Update(settings with mount = Dash)
    S-->>S: save (may fail)
    A->>A: ApplySettingsOnChange(): mount differs from running_mount_
    alt save succeeded
        A->>A: [T] Mount change: restarting, Serial.flush(), esp_restart()
    else save failed
        A->>S: Update(settings with mount = running_mount_)
        Note over S: equal to what the store holds, so nothing is written
    end
```

- `App::Begin()` reads the mount after `SettingsService::Begin()` and before anything that depends on it (`ScreenManager::Begin()`, the Config menu's mount filter).
- `App::ApplySettingsOnChange()` compares `settings.mount` with `running_mount_`. The restart happens in the same `Tick()`, after the save, so a power loss between them leaves the new mount stored and the next boot uses it.
- `SettingsService` reports whether the last `Update()` saved (it already returns `bool`; keep the result for `App`). On a failed save `App` puts the running mount back in memory; because `SettingsStore` only writes fields that differ from what it holds, and the failed mount write left the old value as "held", that second `Update()` writes nothing.
- `ConfigMenu` shows the stored mount in the Mount row and the running mount under About; after a failed save both show the running one again.
- `BootGuard`: `ESP_RST_SW` is `ResetClass::Other`, so neither a warning nor a crash-loop count (v2 code, no change). `Serial.flush()` before `esp_restart()` so the `[T]` line reaches the Wokwi serial.

## One loop pass

The v2 `Tick()` with the new steps in bold:

1. `BootGuard::OnTick(now)`
2. `Inputs::Sample(now)`
3. `ScreenManager::OnButton(event)`
4. `ErrorLog::Expire(now)`
5. `OilSensors::Update(now)`
6. **`SessionTracker::Update(now, readings, warm_at_c)`, log its events**
7. debug error edge, `test_inject::Poll()`
8. **`ReturnTimer::Due(...)` (Cluster with Return to Oil on) and `ScreenManager::RequestReturnHome()`**
9. `ScreenManager::Apply(vehicle, errors_active)` (the navigator masks the lines by profile)
10. `ApplySettingsOnChange()` (**restart on a saved mount change**)
11. `ScreenManager::Update(now, readings, **session snapshot**)`
12. `lv_timer_handler()`, `delay()`

## Layering and files

| Layer | New files |
|---|---|
| `lib/core` | `profile.h`, `screen_set.h`, `return_timer.h`, `session.h`, `format.h`; changes to `types.h`, `navigator.h`, `settings.h`, `settings_menu.h`, `settings_store.h`, `config_menu.h` |
| `src/ui`, `include/ui` | `screen_panel.h`, `value_label.h/.cpp`; new `GaugeSpec`s |
| `src/panels`, `include/panels` | five panels |
| `src/fonts` (new) | generated digits font (Q-34), excluded from `check_format.sh` like `include/icons` |
| `src/app` | `App`: running mount, `SessionTracker`, `ReturnTimer`, restart |
| `tools` | `convert_fonts.sh` (or a note in the font file) recording the `lv_font_conv` command |

`tools/check_layering.sh` needs no change: the new core files include only the standard library and other core headers.

## Memory and size

- RAM: `SessionTracker` and `ReturnTimer` are a few dozen bytes. Five more panel objects in `ScreenManager` are a few hundred bytes together until entered. One LVGL tree at a time, as in v2. Check the heap log (`LogHeapBudget`) on the busiest screen (Pressure: gauge plus labels).
- Flash: five panels and a digits font, estimated 20 to 40 KB on a 722 KB image in a 4.1 MB partition. Measure per phase (`pio run -e release -t size`) and record it in [plan.md](plan.md).

## v2 docs that change when this lands

| Doc | Change |
|---|---|
| `requirements.md` | Mount, display priority per mount, screens, return to Oil, sessions, units |
| `config.md` | New fields, the Screens section, NVS keys, "unit settings have no visible effect" removed |
| `architecture.md` | Profile, screen set, navigator intents, return timer, session, settings menu filter |
| `scenarios.md` | Dash install walk-through, extra screens in the cluster |
| `test.md` | New native suites, new Wokwi parts |
| `hardware.md` | Dash pod install notes (which lines need wiring: power, ground, sender, lights; key and lock optional) |
| `decisions.md` | Agreed Q-22 to Q-35; Q-03 superseded by Q-33 |
| `diagrams/06`, `07` | Navigation and screens |
