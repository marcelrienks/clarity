#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "clarity/core/display_policy.h"
#include "clarity/core/error_log.h"
#include "clarity/core/notification.h"
#include "clarity/core/screen_set.h"
#include "clarity/core/types.h"

namespace clarity::core
{
/// A screen is in view mode when it is shown; a long press activates a screen with actions (Q-44)
enum class ScreenMode : uint8_t
{
    View,
    Active
};

/// What an active screen panel answers to a press it was handed
enum class ScreenAnswer : uint8_t
{
    Stay,      ///< the screen stays active
    Deactivate ///< the screen leaves active mode (the navigator's Deactivate())
};

/// A completed press and when the button went down for it (ButtonFsm::PressStart(), for the timers, Q-55)
struct Press
{
    ButtonEvent event = ButtonEvent::None;
    uint32_t started_at = 0;
};

/// What the shell hands the navigator every pass
struct NavInputs
{
    Conditions conditions{};      ///< the notification conditions: lines after the hold, oil alarm flags
    bool splash_finished = false; ///< read only while the splash is shown
};

/// One thing the shell must do or log, in the order the navigator decided it. The shell turns the log kinds into
/// its `[T]` lines and applies the theme; the order is part of the contract with the Wokwi scenarios.
enum class NavEventKind : uint8_t
{
    Request,                  ///< a transition to `panel` was requested
    LightsOn,                 ///< the lights line went on
    LightsOff,                ///< the lights line went off
    ApplyTheme,               ///< make `theme` the active theme (no effect if it already is)
    KeyPresentActivate,       ///< the key present notification shows
    KeyNotPresentActivate,    ///< the key not present notification shows
    LockEngagedActivate,      ///< the lock notification shows
    KeyPresentDeactivate,     ///< the key present line cleared and no key or lock line is left
    KeyNotPresentDeactivate,  ///< the key not present line cleared and no key or lock line is left
    LockDisengagedDeactivate, ///< the lock line cleared and no key or lock line is left
    ErrorOccurred,            ///< the error notification shows
    ActiveTriggerFound,       ///< a notification left and another one that was behind it shows
    RestoringToUserPanel,     ///< the last notification left: the screen `panel` shows again
    ScreenNext,               ///< a short press moved to the screen `panel`
    ScreenActive,             ///< a long press activated the shown screen
    ScreenView,               ///< the shown screen left active mode by its own answer
    ScreenNoActions,          ///< a long press on a screen without actions
    Deactivated,              ///< a notification took over an active screen
    OverrideDismissed,        ///< a short press dismissed the Key or Lock notification `panel`
    ErrorDismissed,           ///< a short press removed the shown error; `count` entries were active before
    ErrorPanelLongPress,      ///< a long press on the error notification, before the dismiss all
    DismissedAll              ///< a long press dismissed every notification
};

struct NavEvent
{
    NavEventKind kind = NavEventKind::Request;
    PanelId panel = PanelId::Oil;
    ThemeId theme = ThemeId::Day;
    size_t count = 0; ///< ErrorDismissed only
};

/// What the shell does after one navigator call: the events in order, then at most one panel load.
struct NavStep
{
    /// The most events one pass can produce is about 15 (press, lights, theme, three line clears, deactivation,
    /// restoration, activation)
    static constexpr size_t MAX_EVENTS = 32;

    std::array<NavEvent, MAX_EVENTS> events{};
    size_t count = 0;

    bool load = false;                  ///< a panel is to be loaded
    PanelId panel = PanelId::Oil;       ///< the panel to load; the panel on screen means a reload in place
    KeyState key = KeyState::Inactive;  ///< what the key panel shows, if it is the one loaded
    ScreenMode mode = ScreenMode::View; ///< the mode of the screen to load (and of the screen shown)

    bool cancel_press = false;     ///< the shell calls InputSampler::CancelPress(); a press of this pass is dropped
    bool route_to_panel = false;   ///< the shell hands `press` to the active screen panel
    bool skip_splash = false;      ///< the shell tells the splash panel to skip (Q-08); the target loads in this pass
    bool flash_no_actions = false; ///< the shell flashes the shown screen's ring grey
    Press press{};                 ///< the press to hand over, valid with route_to_panel

    void Add(NavEventKind kind, PanelId event_panel = PanelId::Oil, ThemeId event_theme = ThemeId::Day,
             size_t event_count = 0) noexcept
    {
        if (count < MAX_EVENTS)
        {
            events[count++] = {kind, event_panel, event_theme, event_count};
        }
    }
};

/// Decides every panel transition: the functional core of the screen manager (docs/architecture.md, Screens).
/// No LVGL, no logging, no clock: it takes the notification conditions, the press and whether the splash has
/// finished, and returns what to do. The shell (`ScreenManager`) performs the step.
///
/// Two things can be on the display (Q-46). The user's screens, in the order of the screen mask with Config last,
/// each in view mode or active mode; and notifications raised by the system (errors, key, lock), of which the top
/// active, undismissed one covers the current screen. There is no restoration step: when a notification goes, the
/// same rule shows the next one or the screen.
///
/// The pass, in order:
/// 1. The splash holds everything (Q-06). A short press skips it (Q-08), a long press is ignored. A splash that
///    ends by itself cancels the press in progress (Q-58). The start screen loads; notifications are decided
///    from the next pass.
/// 2. The notification decision, made without the press. When what is shown changes (another source, another
///    error entry, another key state, a notification appearing or leaving) the press did not cause it: the step
///    sets `cancel_press` and the press of this pass is dropped (Q-52, Q-58). A notification over an active screen
///    deactivates it (Q-53).
/// 3. Otherwise the press is routed against what is shown. A screen in view mode: short is the next screen, long
///    activates or flashes "no actions". A screen in active mode: the shell hands the press to the panel. A
///    notification: short dismisses it, long dismisses all. What shows after a dismiss is decided in the same
///    pass and is not a change that cancels anything.
/// 4. The theme follows what is shown, the lines are acted on, at most one panel is loaded.
class Navigator
{
  public:
    /// The first panel. A key or lock notification already active shows its panel directly, with no splash;
    /// otherwise the first screen of `effective`, in view mode, behind the splash when `show_splash` is set
    NavStep Begin(const NavInputs &in, ScreenMask effective, bool show_splash) noexcept
    {
        NavStep step;
        effective_ = effective;
        screen_ = First(effective);
        mode_ = ScreenMode::View;
        vehicle_ = in.conditions.vehicle;
        notifications_.Update(in.conditions);

        const Shown top = notifications_.TopHeld();
        EmitLights(vehicle_.lights, step);
        EmitTheme(top.source, vehicle_.lights, step);
        if (top.source != Source::None)
        {
            Present(top, step);
            return step;
        }

        Request(screen_, step);
        if (!show_splash)
        {
            Load(screen_, step);
            return step;
        }
        Load(PanelId::Splash, step);
        return step;
    }

    /// One pass: the notification decision, then the press, then at most one panel load
    NavStep Step(const NavInputs &in, ErrorLog &errors, Press press) noexcept
    {
        NavStep step;
        const VehicleInputs &vehicle = in.conditions.vehicle;
        notifications_.Update(in.conditions);

        if (current_ == PanelId::Splash)
        {
            StepSplash(in, press, step);
            vehicle_ = vehicle;
            return step;
        }

        const Shown now = notifications_.Top(errors);
        if (now != shown_)
        {
            // Not caused by a press: the press in progress, and one completing now, are dropped
            step.cancel_press = true;
        }
        else if (press.event != ButtonEvent::None)
        {
            RoutePress(press, errors, step);
        }

        const Shown final_shown = notifications_.Top(errors); // after a dismiss: what shows next
        EmitLights(vehicle.lights, step);
        EmitTheme(final_shown.source, vehicle.lights, step);
        NoteLinesCleared(vehicle, step);
        Present(final_shown, step);
        step.mode = mode_;
        vehicle_ = vehicle;
        return step;
    }

    /// An active screen answered Deactivate (timer long press, Config Exit). Same pass as the press
    NavStep Deactivate() noexcept
    {
        NavStep step;
        if (mode_ == ScreenMode::Active && shown_.source == Source::None)
        {
            mode_ = ScreenMode::View;
            step.Add(NavEventKind::ScreenView, screen_);
        }
        step.mode = mode_;
        return step;
    }

    /// After a settings change: the screens that take part in the order. Loads nothing. A screen that is shown
    /// and no longer enabled stays until the next short press
    void SetScreens(ScreenMask effective) noexcept
    {
        effective_ = effective;
    }

    /// The panel the last step loaded (Splash before Begin())
    PanelId Current() const noexcept
    {
        return current_;
    }

    /// The current screen, shown or covered by a notification
    PanelId Screen() const noexcept
    {
        return screen_;
    }

    ScreenMode Mode() const noexcept
    {
        return mode_;
    }

    /// The notification on screen; Source::None when the screen shows
    const Shown &ShownNotification() const noexcept
    {
        return shown_;
    }

  private:
    void StepSplash(const NavInputs &in, const Press &press, NavStep &step) noexcept
    {
        const VehicleInputs &vehicle = in.conditions.vehicle;
        EmitLights(vehicle.lights, step);
        EmitTheme(Source::None, vehicle.lights, step);

        const bool skipped = !in.splash_finished && press.event == ButtonEvent::Short;
        if (!in.splash_finished && !skipped)
        {
            return; // a long press is ignored (Q-43)
        }
        // Ending by itself cancels the press in progress (Q-58); a skip has completed its press
        step.cancel_press = in.splash_finished;
        step.skip_splash = skipped;
        Request(screen_, step);
        Load(screen_, step);
        step.mode = mode_;
    }

    void RoutePress(const Press &press, ErrorLog &errors, NavStep &step) noexcept
    {
        if (shown_.source == Source::None)
        {
            RouteScreenPress(press, step);
            return;
        }

        const PanelId panel = PanelFor(shown_.source);
        if (press.event == ButtonEvent::Long)
        {
            if (shown_.source == Source::Error)
            {
                step.Add(NavEventKind::ErrorPanelLongPress);
            }
            notifications_.DismissAll(errors);
            step.Add(NavEventKind::DismissedAll);
            return;
        }
        if (shown_.source == Source::Error)
        {
            step.Add(NavEventKind::ErrorDismissed, panel, ThemeId::Day, errors.Count());
        }
        else if (shown_.source == Source::Key || shown_.source == Source::Lock)
        {
            step.Add(NavEventKind::OverrideDismissed, panel);
        }
        notifications_.Dismiss(shown_, errors);
    }

    void RouteScreenPress(const Press &press, NavStep &step) noexcept
    {
        if (mode_ == ScreenMode::Active)
        {
            step.route_to_panel = true;
            step.press = press;
            return;
        }
        if (press.event == ButtonEvent::Short)
        {
            if (Count(effective_) > 1)
            {
                screen_ = Next(effective_, screen_);
                step.Add(NavEventKind::ScreenNext, screen_);
                Request(screen_, step);
                Load(screen_, step);
            }
            return;
        }
        if (HasActions(screen_))
        {
            mode_ = ScreenMode::Active;
            step.Add(NavEventKind::ScreenActive, screen_);
            return;
        }
        step.Add(NavEventKind::ScreenNoActions, screen_);
        step.flash_no_actions = true;
    }

    /// Makes `top` what is shown, with the events and the load it needs. Does nothing when it already is
    void Present(const Shown &top, NavStep &step) noexcept
    {
        const Shown was = shown_;
        if (top == was)
        {
            return;
        }
        shown_ = top;

        if (top.source == Source::None)
        {
            // The last notification left: the screen returns in view mode
            step.Add(NavEventKind::RestoringToUserPanel, screen_);
            Load(screen_, step);
            return;
        }

        if (mode_ == ScreenMode::Active)
        {
            mode_ = ScreenMode::View;
            step.Add(NavEventKind::Deactivated, screen_);
        }
        if (was.source == Source::Error && top.source == Source::Error)
        {
            return; // the next error: the panel redraws itself from the log
        }

        switch (top.source)
        {
            case Source::Error:
                step.Add(NavEventKind::ErrorOccurred);
                break;
            case Source::Key:
                step.Add(top.key == KeyState::Present ? NavEventKind::KeyPresentActivate
                                                      : NavEventKind::KeyNotPresentActivate);
                break;
            case Source::Lock:
                step.Add(NavEventKind::LockEngagedActivate);
                break;
            case Source::OilPressure:
            case Source::OilTemperature:
            case Source::None:
                break;
        }
        Request(PanelFor(top.source), step);
        // Another notification was behind the one that left (not one that arrived above it)
        if (was.source != Source::None && top.source > was.source)
        {
            step.Add(NavEventKind::ActiveTriggerFound);
        }
        key_ = top.key;
        Load(PanelFor(top.source), step);
    }

    /// The panel of a notification. The oil alarms have no panel yet: their conditions stay false until phase 3
    static constexpr PanelId PanelFor(Source source) noexcept
    {
        switch (source)
        {
            case Source::Key:
                return PanelId::Key;
            case Source::Lock:
                return PanelId::Lock;
            case Source::OilPressure:
            case Source::OilTemperature:
            case Source::Error:
            case Source::None:
                break;
        }
        return PanelId::Error;
    }

    static void Request(PanelId panel, NavStep &step) noexcept
    {
        step.Add(NavEventKind::Request, panel);
    }

    void EmitLights(bool lights, NavStep &step) noexcept
    {
        if (lights != applied_lights_)
        {
            applied_lights_ = lights;
            step.Add(lights ? NavEventKind::LightsOn : NavEventKind::LightsOff);
        }
    }

    /// The theme follows what is shown (Q-46), every pass
    static void EmitTheme(Source shown, bool lights, NavStep &step) noexcept
    {
        step.Add(NavEventKind::ApplyTheme, PanelId::Oil, ThemeFor(shown, lights));
    }

    /// Lines that went off, once no key or lock line is left (the v2 `Override cleared` lines)
    void NoteLinesCleared(const VehicleInputs &now, NavStep &step) const noexcept
    {
        if (now.key_present || now.key_not_present || now.lock)
        {
            return;
        }
        if (vehicle_.key_present)
        {
            step.Add(NavEventKind::KeyPresentDeactivate);
        }
        if (vehicle_.key_not_present)
        {
            step.Add(NavEventKind::KeyNotPresentDeactivate);
        }
        if (vehicle_.lock)
        {
            step.Add(NavEventKind::LockDisengagedDeactivate);
        }
    }

    void Load(PanelId panel, NavStep &step) noexcept
    {
        current_ = panel;
        step.load = true;
        step.panel = panel;
        step.key = key_;
        step.mode = mode_;
    }

    ScreenMask effective_ = 0;
    PanelId screen_ = PanelId::Oil;
    ScreenMode mode_ = ScreenMode::View;
    PanelId current_ = PanelId::Splash;
    Notifications notifications_{};
    Shown shown_{};                     ///< The notification on screen; None while the screen shows
    VehicleInputs vehicle_{};           ///< The lines of the last pass
    KeyState key_ = KeyState::Inactive; ///< What the key panel shows
    bool applied_lights_ = false;       ///< Lights state the theme was last set for (Day at start)
};
} // namespace clarity::core
