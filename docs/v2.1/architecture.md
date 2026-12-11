# v2.1 architecture

How v2.1 fits the v2 code: the mount, screens and notifications, the button model, the oil alarms, sessions and timers. Read [../architecture.md](../architecture.md) first. Every v2 principle holds: functional core and imperative shell, explicit composition, one owner per resource, one transition point, no heap churn in steady state, one thread. This page covers only what is new or changes.

Written in V-00 (2026-12-10) from the agreed decisions Q-22 to Q-59 ([decisions.md](decisions.md)) and the V-31 Wokwi spike. [requirements.md](requirements.md) says what the device does and [screens.md](screens.md) what each screen shows. Where this page and those two disagree, they win and this page is wrong.

## Overview

```mermaid
flowchart TB
    subgraph core["lib/core (new pieces bold)"]
        Profile["**Mount, Profile** (profile.h)"]
        ScreenSet["**ScreenMask, ScreenOrder** (screen_set.h)"]
        Notif["**Notifications** (notification.h)"]
        ErrorLog["ErrorLog (+ shown_at, expiry by level, serial)"]
        Input["InputSampler (+ line hold), ButtonFsm (+ Cancel, press start)"]
        Navigator["Navigator (screens, modes, notifications, press routing)"]
        Oil["**EngineDetector, OilAlarm** (engine.h, oil_alarm.h)"]
        Session["**SessionTracker** (session.h)"]
        Timers["**Stopwatch, LapTimer** (stopwatch.h, lap_timer.h)"]
        Format["**format.h**"]
        Policy["display_policy.h (+ ThemeFor, EffectiveBrightness)"]
        Settings["Settings, SettingsStore, SettingsMenu, ConfigMenu (+ mount filter, confirm)"]
    end
    subgraph app["src/app"]
        App["App (running mount, restart, engine, alarms, session, brightness)"]
    end
    subgraph ui["src/ui, src/panels"]
        SM["ScreenManager"]
        SP["**ScreenPanel** base: Oil, Readout, ..., Stopwatch, LapTimer, Config"]
        NP["**NotificationPanel** base: OilAlarm, Error, Key, Lock"]
        Ring["**ModeRing**, **ValueLabel**"]
    end
    App --> Input
    App --> Oil
    App --> Session
    App --> SM
    SM --> Navigator
    Navigator --> Notif
    Navigator --> ScreenSet
    Navigator --> Profile
    Navigator --> ErrorLog
    SM --> SP
    SM --> NP
    SP --> Ring
    SP --> Timers
    SP --> Format
```

Five ideas carry the change:

1. **The mount is fixed for the life of a boot.** `App` reads it once and hands the matching `Profile` to everything that cares. Nothing reacts to the mount setting changing at run time except `App`, which restarts (Q-23). No state mixes the old and new mount.
2. **Two display concepts, one decision.** Screens are what the user chose and moves through; notifications are what the system raises (Q-46). Every pass the navigator shows the top notification that is active and not dismissed, else the current screen. There is no separate restoration step: when a notification goes, the same rule picks what shows next.
3. **The navigator owns the button grammar.** v2 let each panel turn a press into an intent. In v2.1 the press goes to the navigator with the time it started. The navigator handles view mode, notifications and the splash itself, and passes a press to a panel only while that panel is an active screen. The rules for which press does what therefore live in one host-tested place.
4. **A press acts only on what was shown when it went down (Q-52, Q-58).** Any change of what is shown that the press did not cause cancels the press in progress, and a press completing in the same pass is dropped.
5. **Decisions stay pure.** The profile, screen order, notifications, error expiry, line hold, button cancel, engine detection, alarms, sessions, timers, formatting and brightness are all in `lib/core` with no clock, LVGL or Arduino. Time is passed in.

## Mount and profile

`lib/core/include/clarity/core/profile.h`, pure, `constexpr`, host-tested (`test_profile`):

```cpp
enum class Mount : uint8_t
{
    Cluster,
    Dash
};

/// What follows from a mount. Fixed data: nothing here is a user preference
struct Profile
{
    Mount mount;
    bool key_lock_notifications; ///< the key and lock lines raise notifications (Q-24)
    ScreenMask forced;           ///< screens that are always on and have no toggle (Cluster: Oil)
    ScreenMask default_mask;     ///< enabled when nothing is stored
};

inline constexpr Profile CLUSTER_PROFILE{Mount::Cluster, true, SCREEN_OIL, CLUSTER_DEFAULT_MASK};
inline constexpr Profile DASH_PROFILE{Mount::Dash, false, 0, DASH_DEFAULT_MASK};

constexpr const Profile &ProfileFor(Mount mount) noexcept;

/// Clears the lines the profile does not act on. The navigator only sees the result. Lights are untouched
constexpr VehicleInputs ApplyProfile(VehicleInputs in, const Profile &profile) noexcept;
```

- In the Dash mount the key and lock lines are still sampled and debounced; `ApplyProfile` clears them before the navigator sees them, so no notification and no `[T] Override` line can come from them.
- The profile is data, so a third mount later is one more row, not new branches.
- `ToString(Mount)` goes in `types.h` for `[T] Mount: %s` and the About row.

## Screens

`lib/core/include/clarity/core/screen_set.h`, pure, `constexpr`, host-tested (`test_screen_set`):

```cpp
using ScreenMask = uint16_t; ///< bit i is SCREEN_ORDER[i]; stored as an NVS int, so room to grow

/// Fixed order (Q-25). Append-only: a stored mask bit must never change meaning
inline constexpr PanelId SCREEN_ORDER[] = {PanelId::Oil,    PanelId::Readout, PanelId::Pressure,  PanelId::Temperature,
                                           PanelId::WarmUp, PanelId::Session, PanelId::Stopwatch, PanelId::LapTimer};
static_assert(/* each entry at its released index */);

inline constexpr ScreenMask SCREEN_OIL = 1u << 0;
inline constexpr ScreenMask CLUSTER_DEFAULT_MASK = SCREEN_OIL;              // Oil, Config
inline constexpr ScreenMask DASH_DEFAULT_MASK = 0b0011'0011;                // Oil, Readout, Warm-up, Session, Config
inline constexpr ScreenMask IMPLEMENTED = SCREEN_OIL;                       // widened as phases 4 to 7 add screens

constexpr ScreenMask Effective(ScreenMask stored, const Profile &profile) noexcept; ///< (stored | forced) & IMPLEMENTED
constexpr PanelId First(ScreenMask effective) noexcept;              ///< first enabled screen, else Config
constexpr PanelId Next(ScreenMask effective, PanelId current) noexcept; ///< next in order, Config last, wrapping
constexpr size_t Count(ScreenMask effective) noexcept;               ///< enabled screens plus Config
constexpr bool HasActions(PanelId screen) noexcept;                  ///< Config, Stopwatch, LapTimer
constexpr bool IsScreen(PanelId panel) noexcept;                     ///< in SCREEN_ORDER, or Config
```

- Config is not in `SCREEN_ORDER` and has no bit: it is always present and always last (Q-43). An empty mask gives the order "Config" alone, which is allowed (requirements 2.1 item 4).
- `Next(mask, Config)` is `First(mask)`. A mask change while Config is shown therefore needs no special case: the next short press after leaving the menu goes to the first screen of the new order (requirements 2.1 item 6).
- `IMPLEMENTED` lets the Dash default mask name all its screens from phase 2 while only Oil exists. Each phase that adds a screen sets its bit in the same commit.

`PanelId` gains `Readout`, `Pressure`, `Temperature`, `WarmUp`, `Session`, `Stopwatch`, `LapTimer` and `OilAlarm`, appended. `PanelId` values are not stored (only mask bits and the legacy panel name strings are), so only `SCREEN_ORDER` is append-only. `ToString(PanelId)` and `panel_names` gain the class names (`ReadoutPanel`, ..., `OilAlarmPanel`) for `[T] Panel loaded: %s`.

## Notifications

`lib/core/include/clarity/core/notification.h`, pure, host-tested (`test_notification`). It holds only the state of the held sources. The latched ones (errors) are the `ErrorLog` entries themselves, so nothing is stored twice.

```cpp
/// Priority order (Q-37): lower value shows first
enum class Source : uint8_t
{
    OilPressure,
    OilTemperature,
    Error,
    Key,
    Lock,
    None
};

/// The conditions, built every pass by the shell
struct Conditions
{
    bool oil_pressure_low = false;     ///< OilAlarm: fired and not cleared
    bool oil_temperature_high = false;
    VehicleInputs vehicle{};           ///< after the line hold (Q-50) and ApplyProfile
};

/// What is shown, with enough identity to tell a change (Q-58)
struct Shown
{
    Source source = Source::None;
    KeyState key = KeyState::Inactive; ///< Key only
    uint32_t error_serial = 0;         ///< Error only: ErrorLog serial of the entry shown
};

class Notifications
{
  public:
    /// Every pass. Re-arms a dismissed held source when its condition has cleared (the condition itself already
    /// carries the clearing rule: the 2 s line hold, the alarm margin), and Key on a key state change
    void Update(const Conditions &conditions) noexcept;

    /// The top active, undismissed notification; for Error the ErrorLog's top entry. Source::None when nothing
    Shown Top(const ErrorLog &errors) const noexcept;

    void Dismiss(Source held) noexcept;       ///< short press on a held source
    void DismissAllHeld() noexcept;           ///< long press: every held source that is active

  private:
    struct Held
    {
        bool active = false;
        bool dismissed = false;
    };
    std::array<Held, 4> held_{};              ///< OilPressure, OilTemperature, Key, Lock
    KeyState last_key_ = KeyState::Inactive;
};

/// The theme for what is shown: Error for the oil alarms and errors, the lights theme otherwise (Q-05, Q-46)
constexpr ThemeId ThemeFor(Source shown, bool lights) noexcept;
```

- A dismissed held source stays hidden while its condition holds and re-arms when the condition goes false. A source that goes false while not dismissed simply stops showing. No timeout.
- A source that becomes active while another one is dismissed shows (requirements 3.3 item 3). Each source has its own flag.
- The oil alarm's acknowledge is this dismiss. `OilAlarm` has no acknowledged state of its own: "fires again only after recovery" is the held re-arm rule, with recovery defined by the alarm's clearing margin (Q-39, Q-46).
- `KeyState` decides what the Key panel shows; present wins over not present (v2 `ResolveDisplay`).
- The splash holds every notification back (Q-06): the navigator does not ask for `Top()` while the splash runs.

### ErrorLog changes

`error_log.h`, host-tested (`test_error_log`), for Q-56 and Q-57:

```cpp
struct ErrorInfo
{
    ...                      // v2 members, minus `acknowledged`
    uint32_t serial = 0;     ///< unique per report, never 0; tells two entries apart (Q-58)
    uint32_t shown_at = 0;   ///< when it first showed; 0 = not shown yet
};

class ErrorLog
{
  public:
    static constexpr uint32_t WARNING_EXPIRY_MS = 3000; // Q-56
    static constexpr uint32_t ERROR_EXPIRY_MS = 5000;   // critical: never

    size_t Top() const noexcept;                      ///< most severe, then oldest; Count() when empty
    void MarkShown(uint32_t serial, uint32_t now) noexcept; ///< sets shown_at once
    void RemoveSerial(uint32_t serial) noexcept;      ///< a press, any level (Q-57)
    void Expire(uint32_t now) noexcept;               ///< shown entries past their level's time
    ...                                               // Report, Count, At, Clear, Revision as v2
};
```

- `DismissAt()` and `acknowledged` go. `Top()` replaces `ErrorPanel::NextToView()`; it is the order the error notifications show in.
- `Report()` no longer expires anything on the way in (v2 did, by report time). The drop rule for a full log is unchanged.
- An entry with `shown_at == 0` never expires, so an entry behind an oil alarm or the splash waits.

## Input changes

### Line hold (Q-50)

`InputSampler` wraps the key present, key not present and lock lines in a hold, after the 30 ms debounce: a line reads on from its first debounced rising edge until it has been debounced off for `LINE_OFF_HOLD_MS` (2000). The lights line has no hold. `Vehicle()` returns the held states. Host-tested in `test_input_sampler`.

### Button cancel and press start (Q-52, Q-55)

`ButtonFsm`, host-tested (`test_button_fsm`):

```cpp
/// Drops the press in progress: nothing is reported until the button is released. True when a press was in progress
constexpr bool Cancel() noexcept;

/// When the button went down for the press last reported (valid with a Short or Long event)
constexpr uint32_t PressStart() const noexcept;
```

`Cancel()` moves `Pressed` or `LongFired` to a new `Cancelled` state that only waits for the release. The timing is unchanged. `InputSampler` forwards both as `CancelPress()` and `PressStart()`.

## Navigator

The functional core of the display, as in v2: no LVGL, no logging, no clock. It now also owns the current screen and its mode, decides what the button does, and dismisses notifications. Host-tested (`test_navigator`).

```cpp
enum class ScreenMode : uint8_t { View, Active };

struct Press
{
    ButtonEvent event = ButtonEvent::None;
    uint32_t started_at = 0; ///< ButtonFsm::PressStart(), for the timers (Q-55)
};

struct NavInputs
{
    Conditions conditions;   ///< notification conditions (profile and line hold applied)
    bool splash_finished;    ///< read only while the splash is shown
};

class Navigator
{
  public:
    NavStep Begin(const NavInputs &in, const Profile &profile, ScreenMask effective, bool show_splash) noexcept;

    /// One pass: notification decision, then the press, then at most one panel load
    NavStep Step(const NavInputs &in, ErrorLog &errors, Press press) noexcept;

    /// An active screen asked to leave active mode (timer long press, Config Exit or Back). Same pass
    NavStep Deactivate() noexcept;

    void SetScreens(ScreenMask effective) noexcept; ///< after a settings change; no load

    PanelId Current() const noexcept;               ///< panel on screen
    PanelId Screen() const noexcept;                ///< current screen, shown or covered
    ScreenMode Mode() const noexcept;
    Shown ShownNotification() const noexcept;
};
```

`Step()` takes the `ErrorLog` by reference because a dismiss on the error panel removes an entry and the next notification must be decided in the same pass. Both are core types, so the navigator stays host-testable with a real `ErrorLog`.

### The pass, in order

1. **Splash.** While the splash is shown nothing else is decided. A short press goes to the splash panel (skip, Q-08); a long press is ignored (Q-43). When the splash finishes, the start screen loads (step 5 runs on the next pass).
2. **Decide without the press.** Run `Notifications::Update()`, then work out what would be shown now: `Top()` if any, else the current screen.
3. **Compare (Q-58).** If that differs from what is shown (another source, another error serial, another key state, or a notification appearing or leaving), the change was not caused by a press. The step sets `cancel_press`, drops this pass's press, and goes to step 5. A notification that shows over an active screen also deactivates it (Q-53): `Deactivated` event, the mode goes to view.
4. **Route the press** against what is shown:

   | Shown | Short | Long |
   |---|---|---|
   | Screen, view mode | `NextScreen`: `Next()`; nothing if `Count() == 1` | `HasActions`: mode to active, `ScreenActive`. Otherwise `ScreenNoActions` (grey ring flash) |
   | Screen, active mode | To the panel (`route_to_panel`) | To the panel |
   | Oil alarm | `Dismiss(source)`, `OilAlarmAcknowledged` | Dismiss all (below) |
   | Error | `RemoveSerial(shown)`, `ErrorDismissed` (count before) | Dismiss all |
   | Key, Lock | `Dismiss(source)`, `OverrideDismissed` | Dismiss all |

   Dismiss all is `DismissAllHeld()` plus `ErrorLog::Clear()`, event `DismissedAll`; on the error panel `ErrorPanelLongPress` comes first, so the v2 `ErrorPanel: long press, clearing all` line stays. After a dismiss, step 2 runs again to pick what shows next. That change was caused by the press, so it cancels nothing.
5. **Load** at most one panel, as v2: the notification panel, or the current screen in its mode. When a notification leaves and the screen returns, `RestoringToUserPanel` keeps `[T] Restore: %s`. When another notification is next, `ActiveTriggerFound` keeps `[T] Restore: override still active`. The v2 activate and clear events for key and lock keep their lines.

The theme is applied every pass from `ThemeFor(shown, lights)`, as v2 applied `EffectiveTheme`. v2's special case of remembering the lines while the error panel is shown goes: the error panel is now just the top notification, and the lines are acted on every pass.

### Events and the step

`NavEventKind` gains `ScreenNext`, `ScreenActive`, `ScreenView`, `ScreenNoActions`, `Deactivated`, `OverrideDismissed` (panel Key or Lock), `OilAlarmAcknowledged`, `ErrorDismissed`, `ErrorPanelLongPress`, `DismissedAll` and `PressCancelled`. `NavStep` gains:

```cpp
bool cancel_press = false;   ///< the shell calls InputSampler::CancelPress()
bool route_to_panel = false; ///< the shell hands `press` to the active screen panel
Press press{};
ScreenMode mode = ScreenMode::View; ///< mode of the screen loaded or shown
bool flash_no_actions = false;
```

`MAX_EVENTS` (32) still covers the worst pass: at most one press, one dismiss and one restoration more than v2.

`NavIntent` (`OpenConfig`, `ExitConfig`, `ClearErrors`) goes. Panels no longer answer a press with an intent: a screen panel in active mode answers with `ScreenAnswer::Stay` or `ScreenAnswer::Deactivate`, and nothing else answers at all.

### Begin

- The start screen is `First(effective)`, in view mode (Q-27). The Default Panel setting is gone (Q-43).
- Cluster: a key or lock line active at boot shows its notification at once, with no splash, as v2. Dash: the profile has cleared them.
- An oil alarm or an error cannot exist yet at boot, except the reset warning (v2), which waits for the splash.

## Shell: ScreenManager

- `Begin(in, profile, effective, show_splash)` passes the profile and mask to the navigator.
- `Apply(now, in, press)` replaces v2's `OnButton()` plus `Apply()`:
  1. `step = navigator_.Step(in, errors_, press)`.
  2. If `step.cancel_press`: `inputs_.CancelPress()`. Log `[T] Button: cancelled` when it returns true or when `press.event` was dropped.
  3. If `step.route_to_panel`: `ScreenPanel::OnActiveButton(press, now)`. On `Deactivate`, execute `navigator_.Deactivate()` in the same pass.
  4. Execute the events (logs, theme) and the load, as v2.
  5. If an error is shown: `errors_.MarkShown(serial, now)`.
  6. On `Deactivated` (a notification over an active screen), call `ScreenPanel::OnDeactivated(now)` before the notification panel loads. A running timer stops at that moment.
- `Update(now, data)` hands `ScreenData` to the shown screen panel (`SetData()`, also before `Enter()`), then calls its `Update(now)`. The oil alarm panel gets the readings the same way.
- `ApplySettings(settings)` hands a copy to every screen panel and to the oil alarm panel, and `SetScreens(Effective(mask of the running mount, profile))` to the navigator.
- Owns every panel as a long-lived member, as v2. Only the shown one has an LVGL tree. The two timer panels keep their timer state in the member, so final values show again after a visit (requirements 5 item 4).

```cpp
struct ScreenData
{
    OilReadings oil;          ///< with the plausibility flags (Q-48)
    SessionSnapshot session;  ///< phase 5
};
```

## Panels

```mermaid
classDiagram
    Panel <|-- SplashPanel
    Panel <|-- ScreenPanel
    Panel <|-- NotificationPanel
    ScreenPanel <|-- OemOilPanel
    ScreenPanel <|-- ReadoutPanel
    ScreenPanel <|-- PressurePanel
    ScreenPanel <|-- TemperaturePanel
    ScreenPanel <|-- WarmUpPanel
    ScreenPanel <|-- SessionPanel
    ScreenPanel <|-- StopwatchPanel
    ScreenPanel <|-- LapTimerPanel
    ScreenPanel <|-- ConfigPanel
    NotificationPanel <|-- OilAlarmPanel
    NotificationPanel <|-- ErrorPanel
    NotificationPanel <|-- KeyPanel
    NotificationPanel <|-- LockPanel
```

`Panel` loses `OnButton()`. `SplashPanel` gains `Skip()`. Every v2 LVGL ownership rule holds: only `Exit()` deletes, widgets hold non-owning pointers, animations use objects of the tree, and panels own no `lv_timer`.

### ScreenPanel

`include/ui/screen_panel.h`:

```cpp
class ScreenPanel : public Panel
{
  public:
    void SetMode(ScreenMode mode);                ///< before Enter() and on every mode change
    void FlashNoActions(uint32_t now);            ///< grey ring for 500 ms
    virtual void SetData(const ScreenData &data); ///< every pass while shown, and before Enter()
    virtual void ApplySettings(const Settings &settings);
    virtual ScreenAnswer OnActiveButton(Press press, uint32_t now); ///< only screens with actions
    virtual void OnDeactivated(uint32_t now);     ///< a notification took over while active
  protected:
    virtual void OnModeChanged(ScreenMode mode);  ///< show or hide the layer for the mode
};
```

- **Mode ring** (`ModeRing`, `src/ui`): 32 short `lv_line` segments (4 px, radius 116 to 120 px) drawn last so they are on top, not one circle object: LVGL redraws a changed object's whole box, so a full-size ring redraws the whole display. Accent colour while active, grey during the no-actions flash, hidden in view mode. `Update(now)` ends the flash. The state and its `[T] Mode ring: ...` logs run in every build; the Wokwi test envs define `CLARITY_TEST_NO_MODE_RING` and draw nothing (the sim is too slow to redraw Oil with it).
- A mode change does not reload the panel. Each screen with actions builds both its view layer and its active layer in `Build()` and `OnModeChanged()` toggles `LV_OBJ_FLAG_HIDDEN`, so rule 1 (only `Exit()` deletes) holds. For Config the view layer is the card (gear icon, `SETTINGS`, `long: open`) and the active layer is the v2 menu wheel.
- Numbers go through `ValueLabel` (`src/ui`): it formats with `format.h` into a fixed buffer, compares the text with what is drawn, and redraws only on a change. It applies the danger colour from the thresholds and shows `--` for no value and for an implausible one (Q-48).
- Theme changes are applied in `Update()` when the theme id changed, as `OemOilPanel` does in v2.

### Screens with actions

| Panel | `OnActiveButton` short | `OnActiveButton` long | `OnDeactivated` |
|---|---|---|---|
| `ConfigPanel` | `ConfigMenu::Next()`, as v2 | `ConfigMenu::Activate()`, as v2; `MenuActionKind::Exit` returns `Deactivate` | the menu closes; nothing is lost (saved per choice) |
| `StopwatchPanel` | `Start(press.started_at)` or `Stop(press.started_at)` | `Stop(press.started_at)`, returns `Deactivate` | `Stop(now)` |
| `LapTimerPanel` | `Press(press.started_at)`: start lap 1, or end the lap and start the next | `Stop(press.started_at)`, returns `Deactivate` | `Stop(now)` |

Activation (the navigator's `ScreenActive`) calls `OnModeChanged(Active)`. The timers reset there (`[T] Timer: reset`) and Config resets its menu to the main menu, row 0.

### NotificationPanel

The base draws the hint at the bottom in Montserrat 12, in the same place on every notification panel (requirements 3.3 item 6). Notification panels have no mode and no ring, and take no presses.

| Panel | New in v2.1 |
|---|---|
| `OilAlarmPanel` | `SetAlarm(Source)`, the live value through `ValueLabel` in the selected unit, `LOW` or `HIGH`, the v2 icons in red, hint `short: ok, long: all` |
| `ErrorPanel` | Shows `ErrorLog::Top()` (was `NextToView()`), count `errors: N`, hint `short: next, long: all` |
| `KeyPanel`, `LockPanel` | Hint `short: hide, long: all` |

## Oil: engine and alarms

`OilReadings` gains `pressure_plausible` and `temperature_plausible` from `AnalogChannel::Plausible()` (Q-48). The value fields keep v2's held last good value, so the gauges are unchanged.

`lib/core/include/clarity/core/engine.h`, host-tested (`test_engine`):

```cpp
inline constexpr float ENGINE_START_BAR = 0.3f;   // Q-29
inline constexpr uint32_t ENGINE_START_MS = 2000;
inline constexpr float ENGINE_STOP_BAR = 0.2f;
inline constexpr uint32_t ENGINE_STOP_MS = 5000;

enum class EngineChange : uint8_t { None, Started, Stopped };

class EngineDetector
{
  public:
    /// No valid, plausible reading: cannot start; while running, the state and the timers freeze
    EngineChange Update(uint32_t now, const OilReadings &readings) noexcept;
    bool Running() const noexcept;
    bool HasRun() const noexcept; ///< since power-on; arms the pressure alarm (Q-38)
};
```

`lib/core/include/clarity/core/oil_alarm.h`, host-tested (`test_oil_alarm`):

```cpp
struct AlarmThresholds
{
    float pressure_below_bar;   ///< Settings: Alarm Below (Q-40)
    float temperature_above_c;  ///< Settings: Alarm Above
};

inline constexpr uint32_t PRESSURE_CONFIRM_MS = 1000;    // Q-38
inline constexpr uint32_t TEMPERATURE_CONFIRM_MS = 2000; // requirements 4 item 2
inline constexpr uint32_t ALARM_CLEAR_MS = 2000;         // Q-39
inline constexpr float PRESSURE_MARGIN_BAR = 0.2f;
inline constexpr float TEMPERATURE_MARGIN_C = 5.f;

struct AlarmEvents { bool pressure_fired, temperature_fired, pressure_cleared, temperature_cleared; };

class OilAlarm
{
  public:
    /// The pressure alarm only once engine_has_run. An invalid or implausible reading neither fires nor clears:
    /// that alarm's confirmation timer restarts and its state holds
    AlarmEvents Update(uint32_t now, const OilReadings &readings, bool engine_has_run,
                       const AlarmThresholds &thresholds) noexcept;
    bool PressureLow() const noexcept;
    bool TemperatureHigh() const noexcept;
};
```

`App` owns one `EngineDetector` and one `OilAlarm`, updates them every pass after `OilSensors::Update()` (whatever is shown, as the sensors are, Q-21), and logs `[T] Engine: running`, `[T] Engine: stopped`, `[T] Oil alarm: pressure low`, `[T] Oil alarm: temperature high` and `[T] Oil alarm: cleared` from the returned changes. `PressureLow()` and `TemperatureHigh()` go into `Conditions`.

The gauges' danger zones follow the same thresholds: the `GaugeSpec` danger start becomes a value the panel sets from the settings, not a constant. With the default thresholds the v2 gauges are unchanged.

### Brightness

`display_policy.h` gains:

```cpp
inline constexpr uint8_t ALARM_BRIGHTNESS_FLOOR_PCT = 50; // Q-51

/// Night Brightness while the lights line is on (Q-35), Brightness otherwise; at least the floor while an
/// oil alarm is the notification shown
constexpr uint8_t EffectiveBrightness(uint8_t day_pct, uint8_t night_pct, bool lights, bool oil_alarm_shown) noexcept;
```

`App` computes it every pass and calls `DisplayDriver::SetBrightness()` only when the value changes. Host-tested in `test_display_policy`.

## Sessions

`lib/core/include/clarity/core/session.h`, host-tested (`test_session`). Provisional rules (Q-30 deferred):

```cpp
inline constexpr uint32_t SESSION_SETTLE_MS = 10000;

enum class SessionState : uint8_t { None, Running, Stopped };

struct SessionSnapshot
{
    SessionState state = SessionState::None;
    uint32_t run_ms = 0;              ///< since engine start; frozen when stopped
    bool has_extremes = false;        ///< after the settle time, from plausible readings only (Q-48)
    float pressure_min_bar = 0.f, pressure_max_bar = 0.f;
    float temperature_min_c = 0.f, temperature_max_c = 0.f;
    bool has_start_temperature = false;
    float start_temperature_c = 0.f;
    bool warm = false;
    uint32_t warm_ms = 0;             ///< start to Warm At; 0 when started warm
};

class SessionTracker
{
  public:
    /// Every pass, with the engine change of this pass. A Started change resets the session
    SessionEvents Update(uint32_t now, EngineChange change, const OilReadings &readings, float warm_at_c) noexcept;
    const SessionSnapshot &Snapshot() const noexcept;
};
```

`App` owns it, logs `[T] Warm-up: reached` once per session, and puts `Snapshot()` into `ScreenData`. RAM only. The tracker works in bar and °C; units are applied only by `format.h` (Q-33).

## Timers

`lib/core/include/clarity/core/stopwatch.h` and `lap_timer.h`, host-tested (`test_timers`). Every time is passed in, and every difference is unsigned (`millis()` wraps after 49 days).

```cpp
class Stopwatch
{
  public:
    void Reset() noexcept;
    void Start(uint32_t at) noexcept;         ///< continues from the stopped time
    void Stop(uint32_t at) noexcept;          ///< no effect when not running
    uint32_t Elapsed(uint32_t now) const noexcept;
    bool Running() const noexcept;
};

class LapTimer
{
  public:
    void Reset() noexcept;
    void Press(uint32_t at) noexcept;         ///< first: start lap 1; then: end the lap, start the next
    void Stop(uint32_t at) noexcept;          ///< the open lap is not counted (requirements 5 item 5)
    uint32_t Current(uint32_t now) const noexcept;
    uint16_t Lap() const noexcept;
    bool HasLast() const noexcept;  uint32_t Last() const noexcept;
    bool HasBest() const noexcept;  uint32_t Best() const noexcept;
    bool Running() const noexcept;
};
```

The panels log `[T] Timer: reset`, `Timer: start`, `Timer: stop` and `Timer: lap`. Every event takes the press-down time (Q-55), except the stop caused by a notification, which takes the time the notification showed.

## Formatting

`lib/core/include/clarity/core/format.h`, host-tested (`test_format`). Writes into a caller's fixed buffer with `snprintf`, so the frame path does not allocate:

```cpp
size_t FormatPressure(float bar, bool valid, PressureUnit unit, char *buf, size_t size) noexcept;   // "3.4", "49", "340", "--"
size_t FormatTemperature(float c, bool valid, TemperatureUnit unit, char *buf, size_t size) noexcept; // "92", "198", "--"
enum class DurationStyle : uint8_t { MinSec, HourMinSec };
size_t FormatDuration(uint32_t ms, DurationStyle style, char *buf, size_t size) noexcept;
       // MinSec (Warm-up): "04:12", from 100 minutes "1:40" (h:mm). HourMinSec (Session): "1:12:05"
size_t FormatTimer(uint32_t ms, bool pad_minutes, char *buf, size_t size) noexcept;
       // Stopwatch (pad): "02:47.3"; Lap Timer: "2:47.3", "12:47.3"; both from one hour: "1:02:47"
const char *UnitLabel(PressureUnit unit) noexcept;                    // "bar", "PSI", "kPa"
const char *UnitLabel(TemperatureUnit unit) noexcept;                 // "°C", "°F"
```

`valid` is `has_* && *_plausible`. Rounding is `lround` of the converted value at the shown precision.

## Settings

### Fields

| Field | Type | Default | Options (`setting_options`) | Section |
|---|---|---|---|---|
| `mount` | `Mount` | `Cluster` | `MOUNTS` {Cluster, Dash} | System |
| `cluster_screens` | `ScreenMask` | `CLUSTER_DEFAULT_MASK` | any mask within `SCREEN_ORDER` | Screens |
| `dash_screens` | `ScreenMask` | `DASH_DEFAULT_MASK` | same | Screens |
| `pressure_alarm_bar` | `float` | 0.5 | `PRESSURE_ALARM_BAR` {0.3, 0.5, 0.8, 1.0, 1.5} | Oil Press. |
| `temperature_alarm_c` | `uint8_t` | 100 | `TEMPERATURE_ALARM_C` {90, 100, 110, 120} | Oil Temp. |
| `warm_at_c` | `uint8_t` | 80 | `WARM_AT_C` {60, 70, 80, 90} | Oil Temp. |
| `night_brightness_pct` | `uint8_t` | 100 | `BRIGHTNESS_PCT` | Display |
| ~~`default_panel`~~ | | | removed (Q-43) | |

All join `operator==`.

### NVS

| Namespace | Key | Type | Notes |
|---|---|---|---|
| `cfg_system` | `mount` | string, `Cluster` or `Dash` | Readable in a dump, like the panel names |
| `cfg_screens` (new) | `cluster_mask` | int | |
| | `dash_mask` | int | |
| `cfg_oil_pressur` | `alarm` | float | Like `offset` |
| `cfg_oil_tempera` | `alarm` | int | |
| | `warm_c` | int | |
| `cfg_style_manag` | `night_pct` | int | The namespace that holds `brightness` |
| `cfg_system` | `default_panel` | | No longer read; left in place |

- All names fit the 15 character limit; extend the `static_assert`s.
- No migration and no schema change: every new key is missing on a v2 device, so it takes its default, which is v2 behaviour plus the alarms. `CURRENT_SCHEMA` stays 1.
- An invalid stored value (an unknown mount string, a mask with bits outside `SCREEN_ORDER`, an option not in its list) is replaced by the default and logs `[T] Invalid stored setting replaced by default`, as v2. An empty Dash mask is valid.
- The forced Oil bit is not stored into `cluster_screens`; `Effective()` adds it.

### Menu

`SettingField` and `SettingSection` gain a mount filter, and fields gain unit-dependent labels:

```cpp
inline constexpr uint8_t FOR_CLUSTER = 1, FOR_DASH = 2, FOR_BOTH = 3;

struct SettingField
{
    ...                                                     // v2 members unchanged
    uint8_t mounts = FOR_BOTH;
    const char *const *(*labels_for)(const Settings &) = nullptr; ///< labels in the selected unit (Q-33)
};
struct SettingSection { ...; uint8_t mounts = FOR_BOTH; };
```

- **Unit labels** are fixed tables, one per unit, picked by `labels_for` (no formatting at run time): Alarm Below `bar`, `PSI` or `kPa`; Alarm Above and Warm At `C` or `F`. The values are in [requirements.md](requirements.md#8-config). The stored value stays in bar or °C.
- **Screen toggles** are toggle fields over one bit of the running mount's mask: a template `ScreenToggle<Bit>` next to `Field<Binding>`, reading `settings.mount` to pick the mask. Oil is `FOR_DASH`. A screen's row is added to the table in the phase that implements it.
- **Mount filter.** `ConfigMenu` takes the running mount in its constructor and skips rows and sections that do not match. `MenuRow::index` stays the index into the static table, so `Activate()` is unchanged. `SETTINGS_MENU` stays a `constexpr` table (Q-14).
- **Mount confirmation** (Q-23). Choosing the Mount option that differs from `settings.mount` does not return `ChooseOption`. `ConfigMenu` enters a confirm state (a flag like `about_`) with rows `Cancel` (row 0) and `Restart as <mount>`. It returns `MenuActionKind::ConfirmMount` so the panel draws the warning view. `Cancel` returns `MountCancelled` and goes back to the System section (`[T] Mount change: cancelled`). `Restart as ...` returns `ChooseOption` for the Mount field. Choosing the mount already in use changes nothing.
- **Exit and Back** from the main menu return `MenuActionKind::Exit`. `ConfigPanel` answers `Deactivate`, and the card shows (`[T] Screen: view`).
- About gains `Mount: <running mount>`; `MenuText` gains its label.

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
    A->>M: Begin(in, profile, Effective(mask of the mount), show_splash)
    Note over C: later: Config, System, Mount, Dash, Restart as Dash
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

- `App::Begin()` reads the mount after `SettingsService::Begin()` and before anything that depends on it (`ScreenManager::Begin()`, the menu filter).
- The restart happens in the same `Tick()` as the save. A power loss between them leaves the new mount stored, and the next boot uses it.
- `SettingsService::Update()` already returns whether the save succeeded; `App` keeps the result. On a failed save `App` puts the running mount back. `SettingsStore` only writes fields that differ from what it holds, and the failed write left the old value as held, so this second `Update()` writes nothing. A later save of another setting therefore cannot store the new mount (Q-23). The "Saving settings failed" warning shows and deactivates Config (Q-53).
- `BootGuard`: `ESP_RST_SW` is `ResetClass::Other`, so neither a warning nor a crash-loop count (v2 code, no change). `Serial.flush()` before `esp_restart()` so the line reaches the Wokwi serial.

## One loop pass

The v2 `Tick()`, with the changes in bold:

1. `BootGuard::OnTick(now)`
2. `Inputs::Sample(now)`: debounce, **line hold**, button event **and press start**; log `Button: short` or `Button: long`
3. debug error edge, `test_inject::Poll()`
4. `ErrorLog::Expire(now)` **(by level, from `shown_at`)**
5. `OilSensors::Update(now)`
6. **`EngineDetector::Update()`, `OilAlarm::Update()`, `SessionTracker::Update()`; log their changes**
7. **`ScreenManager::Apply(now, in, press)`**: navigator step (notification decision, then the press), press cancel, active-screen press, events, at most one load, `MarkShown` (replaces v2's `OnButton()` and `Apply()`)
8. `ApplySettingsOnChange()` (**restart on a saved mount change**)
9. **`EffectiveBrightness()` and `SetBrightness()` when it changed**
10. `ScreenManager::Update(now, **ScreenData**)`
11. `lv_timer_handler()`, `delay()`

v2 handed the button to the panel before the vehicle lines were looked at. v2.1 decides the notification first and the press second, inside one navigator call (Q-52, Q-58). That is why steps 3 to 6 now come before the press is acted on: a sensor warning, an alarm or a line change in this pass cancels a press completing in this pass. The `Button: short` or `Button: long` line is still logged in step 2, so a dropped press shows as `Button: short` followed by `Button: cancelled`.

## Wokwi inputs (V-31)

V-31 was run on 2026-12-10 with wokwi-cli v0.29.1, the version CI pins, on the `test-wokwi` firmware.

- **Potentiometers work in automation.** `set-control` with `part-id: pot1` (pressure, GPIO 36) or `pot2` (temperature, GPIO 39), `control: position` and a value from 0 to 1 moves the reading. No reading injection in `test_inject` is needed.
- **Response.** The reading follows through the sensor filter over several seconds (0.2 gave 3.5, 3.2, 2.8 and 2.6 bar over 3 s, still falling), so a step should wait for the alarm or engine line it expects, with a timeout of about 10 s, not for a reading value.
- **Direction.** Pressure rises with position (0.8 gave 8.9 bar). Temperature falls with position, because the pot stands in for an NTC (0.2 gave about +8 °C and rising, 0.8 gave -21 °C).
- **Default positions** read 3.5 bar and -15 °C. No part triggers an alarm by default. From phase 3 every part logs `[T] Engine: running` about 2 s after the first reading and arms the pressure alarm; no existing part waits on or against it.
- **Positions for the thresholds**, from the front end (`analog_front_end.h`), assuming a linear pot to 3.3 V: 0 bar at about 0.10, 0.5 bar at about 0.14, pressure implausible below about 0.045; 80 °C at about 0.064, 100 °C at about 0.038, temperature implausible below about 0.006. 0.8 read 8.9 bar where a linear map gives 8.7, so the simulated ADC is not exactly linear. Part 12 starts with a calibration run that logs readings at the positions it uses, and records them in its comments.
- **Restart.** Part 8 (`test-wokwi-failinit`) already shows that the serial session continues across `esp_restart()`: it sees `Test: forced init failure` three times. Part 11 waits for `Mount change: restarting` then `Mount: Dash`. That NVS survives the restart in the simulator is expected; part 11 is the check.

## Layering and files

| Layer | New | Changed |
|---|---|---|
| `lib/core` | `profile.h`, `screen_set.h`, `notification.h`, `engine.h`, `oil_alarm.h`, `session.h`, `stopwatch.h`, `lap_timer.h`, `format.h` | `types.h`, `navigator.h`, `error_log.h` (+ `.cpp`), `button_fsm.h`, `input_sampler.h`, `display_policy.h`, `settings.h`, `settings_menu.h`, `settings_store.h`, `config_menu.h` |
| `src/ui`, `include/ui` | `screen_panel.h/.cpp`, `notification_panel.h/.cpp`, `mode_ring.h/.cpp`, `value_label.h/.cpp`; `GaugeSpec`s `PRESSURE_FULL_GAUGE`, `TEMPERATURE_FULL_GAUGE` | `screen_manager`, `panel.h` (no `OnButton`), `gauge` (danger start from the thresholds; tick labels if missing) |
| `src/panels`, `include/panels` | `ReadoutPanel`, `PressurePanel`, `TemperaturePanel`, `WarmUpPanel`, `SessionPanel`, `StopwatchPanel`, `LapTimerPanel`, `OilAlarmPanel` | every v2 panel (base class, no `OnButton`), `ConfigPanel` (card, confirm view) |
| `src/fonts` (new) | the digits font at 56 px, and at 40 px if V-20 needs it (Q-34) | |
| `src/icons` | gear icon | |
| `src/app` | | `App`: running mount, engine, alarm, session, brightness, restart; `Inputs`: `CancelPress()`, `PressStart()`; `OilSensors`: plausibility flags |
| `include/utilities` | | `test_events.h`: every new `[T]` line |
| `tools` | `convert_fonts.sh` recording the `lv_font_conv` command | |

`tools/check_layering.sh` needs no change: the new core files include only the standard library and other core headers. `src/fonts` is excluded from `check_format.sh`, like `include/icons`.

`LV_USE_ARC` is 0 today. The Warm-up progress arc either turns it on (a few KB) or draws the progress as an `lv_scale` section, which is already on. Decided in V-22 by size.

## Memory and size

- RAM: the new core objects are a few dozen bytes each. Eight more panel objects in `ScreenManager` are a few hundred bytes together until entered. One LVGL tree at a time, as v2. A screen with actions builds both layers, so check the heap log (`LogHeapBudget`) on Config (menu wheel plus card) and on the busiest screen (Pressure: gauge plus labels).
- Flash: eight panels and one or two digits font sizes, estimated 30 to 50 KB on a 717 KB release image in a 4.1 MB partition. Measured per phase and recorded in [plan.md](plan.md#size).

## v2 docs that change when this lands

Each in the same commit as the behaviour it describes (plan ground rules):

| Doc | Change |
|---|---|
| `requirements.md` | Mount, screens and modes, notifications and their presses, press cancel, error expiry, line hold, oil alarms, sessions, timers, units, night brightness |
| `config.md` | Mount, Screens section, alarm thresholds, Warm At, Night Brightness, NVS keys; Default Panel removed; "unit settings have no visible effect" removed (Q-33) |
| `architecture.md` | Profile, screen set, notifications, the navigator's press routing and pass order, error log, button cancel, engine, alarms, sessions, timers, settings menu filter |
| `scenarios.md` | Dash install walk-through, extra screens and timers, an oil alarm |
| `test.md` | New native suites, Wokwi parts 10 to 14, potentiometer control |
| `hardware.md` | Dash install notes: which lines need wiring (power, ground, sender, lights; key and lock not used) |
| `decisions.md` | Already holds Q-22 to Q-59 |
| `diagrams/06`, `07` | Navigation, screens and notifications |
