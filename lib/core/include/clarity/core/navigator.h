#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "clarity/core/display_policy.h"
#include "clarity/core/types.h"

namespace clarity::core
{
/// One thing the shell must do or log, in the order the navigator decided it. The shell turns the log kinds into
/// its `[T]` lines and applies the theme; the order is part of the contract with the Wokwi scenarios.
enum class NavEventKind : uint8_t
{
    Request,                  ///< a transition to `panel` was requested (it may be replaced by a later one)
    LightsOn,                 ///< the lights line went on
    LightsOff,                ///< the lights line went off
    ApplyTheme,               ///< make `theme` the active theme (no effect if it already is)
    KeyPresentActivate,       ///< key present override requested
    KeyNotPresentActivate,    ///< key not present override requested
    LockEngagedActivate,      ///< lock override requested
    KeyPresentDeactivate,     ///< the key present line cleared
    KeyNotPresentDeactivate,  ///< the key not present line cleared
    LockDisengagedDeactivate, ///< the lock line cleared
    ErrorOccurred,            ///< a pending error brings up the error panel
    ActiveTriggerFound,       ///< restoration found an override that is still active
    RestoringToUserPanel      ///< restoration shows the user panel `panel`
};

struct NavEvent
{
    NavEventKind kind = NavEventKind::Request;
    PanelId panel = PanelId::Oil;
    ThemeId theme = ThemeId::Day;
};

/// What the shell does after one navigator call: the events in order, then at most one panel load.
struct NavStep
{
    /// The most events one pass can produce is about 20 (splash, intent, theme, deactivations, override,
    /// error, restoration)
    static constexpr size_t MAX_EVENTS = 32;

    std::array<NavEvent, MAX_EVENTS> events{};
    size_t count = 0;

    bool load = false;                 ///< a panel is to be loaded
    PanelId panel = PanelId::Oil;      ///< the panel to load; the panel on screen means a reload in place
    KeyState key = KeyState::Inactive; ///< what the key panel shows, if it is the one loaded

    void Add(NavEventKind kind, PanelId event_panel = PanelId::Oil, ThemeId event_theme = ThemeId::Day) noexcept
    {
        if (count < MAX_EVENTS)
        {
            events[count++] = {kind, event_panel, event_theme};
        }
    }
};

/// Decides every panel transition: the functional core of the screen manager (docs/architecture.md, Screens).
/// No LVGL, no logging, no time: it takes the debounced vehicle lines, whether errors are pending and whether
/// the splash has finished, and returns what to do. The shell (`ScreenManager`) performs the step.
///
/// Rules, in the order they are applied each pass (a later request replaces an earlier one, so at most one panel
/// is loaded per pass):
/// 1. The splash defers every override (Q-06), including in the pass it finishes. When it finishes its target
///    is loaded; the lines are acted on in the next pass. A short press skipping the splash (Q-08) is the
///    splash's own business: it just reports finished.
/// 2. A pending intent: OpenConfig loads Config, ExitConfig loads the user panel, ClearErrors restores.
/// 3. The vehicle lines. Overrides by priority: key present, key not present, lock (`ResolveDisplay`). A change
///    of the request loads the override, or restores when none is left. A key state change reloads the key panel
///    (same panel, new colour). When one override line clears while another still holds, that override is
///    re-activated.
/// 4. While the error panel is shown, the lines are only remembered and acted on when it is left (restoration).
/// 5. Pending errors load the error panel, after the splash.
/// 6. Restoration shows the override that is still active, otherwise the user panel, without the splash.
///
/// Config is modal over the user panel: entering it does not change the user panel, so exit and restoration both
/// return to it. The theme follows the lights line (`EffectiveTheme`), and is applied every pass while the error
/// panel is not shown.
class Navigator
{
  public:
    /// The first panel. A key or lock line already active shows its panel directly, with no splash; otherwise the
    /// user panel, behind the splash when `show_splash` is set
    NavStep Begin(const VehicleInputs &vehicle, PanelId user_panel, bool show_splash) noexcept
    {
        NavStep step;
        user_panel_ = user_panel;
        vehicle_ = vehicle;
        ApplyTheme(vehicle_, step);

        applied_ = ResolveDisplay(vehicle_, false);
        key_ = applied_.key;
        if (applied_.panel != OverridePanel::None)
        {
            Perform(RequestOverride(applied_, step), step);
            return step;
        }

        Request(user_panel_, step);
        if (!show_splash)
        {
            Load(user_panel_, step);
            return step;
        }
        splash_target_ = user_panel_;
        Load(PanelId::Splash, step);
        return step;
    }

    /// A panel's answer to a button press, kept for the next Step(). A later one replaces an earlier one
    void OnIntent(NavIntent intent) noexcept
    {
        if (intent != NavIntent::None)
        {
            intent_ = intent;
        }
    }

    /// One loop pass. `splash_finished` is only read while the splash is shown
    NavStep Step(const VehicleInputs &vehicle, bool errors_active, bool splash_finished) noexcept
    {
        NavStep step;
        Transition next;

        key_ = ResolveDisplay(vehicle, false).key;

        const bool splash_running = current_ == PanelId::Splash;
        if (splash_running && splash_finished)
        {
            next = Request(splash_target_, step);
        }

        switch (std::exchange(intent_, NavIntent::None))
        {
            case NavIntent::OpenConfig:
                next = Request(PanelId::Config, step);
                break;
            case NavIntent::ExitConfig:
                next = Request(user_panel_, step);
                break;
            case NavIntent::ClearErrors:
                next = RequestRestoration();
                break;
            case NavIntent::None:
                break;
        }

        if (current_ == PanelId::Error)
        {
            // The error panel owns the screen and the Error theme: remember the lines, act on them at restoration
            vehicle_ = vehicle;
        }
        else
        {
            ApplyTheme(vehicle, step);

            if (!splash_running)
            {
                const DisplayRequest request = ResolveDisplay(vehicle, false);
                if (!SameRequest(request, applied_))
                {
                    if (request.panel == OverridePanel::None)
                    {
                        NoteDeactivated(vehicle_, vehicle, step);
                        next = RequestRestoration();
                    }
                    else
                    {
                        next = RequestOverride(request, step);
                    }
                    applied_ = request;
                }
                else if (request.panel != OverridePanel::None && AnyOverrideDeactivated(vehicle_, vehicle))
                {
                    // An override line cleared while another still holds the screen: that override is
                    // re-activated (same panel, reloaded)
                    next = RequestOverride(request, step);
                }
                vehicle_ = vehicle;
            }
        }

        // The errors went (expired) while the error panel is shown with nothing else pending: restore, so the panel
        // does not sit on a stale entry
        if (!splash_running && !errors_active && current_ == PanelId::Error && next.kind == Kind::None)
        {
            next = RequestRestoration();
        }

        // Any pending error, including a warning, brings up the error panel once the splash is done
        if (!splash_running && errors_active && current_ != PanelId::Error)
        {
            step.Add(NavEventKind::ErrorOccurred);
            next = Request(PanelId::Error, step);
        }

        Perform(next, step);
        return step;
    }

    /// The panel the last step loaded (Splash before Begin())
    PanelId Current() const noexcept
    {
        return current_;
    }

    PanelId UserPanel() const noexcept
    {
        return user_panel_;
    }

  private:
    enum class Kind : uint8_t
    {
        None,
        Load,
        Restore
    };
    struct Transition
    {
        Kind kind = Kind::None;
        PanelId panel = PanelId::Oil;
    };

    static bool SameRequest(const DisplayRequest &a, const DisplayRequest &b) noexcept
    {
        return a.panel == b.panel && a.key == b.key;
    }

    static bool AnyOverrideDeactivated(const VehicleInputs &was, const VehicleInputs &now) noexcept
    {
        return (was.key_present && !now.key_present) || (was.key_not_present && !now.key_not_present) ||
               (was.lock && !now.lock);
    }

    static void NoteDeactivated(const VehicleInputs &was, const VehicleInputs &now, NavStep &step) noexcept
    {
        if (was.key_present && !now.key_present)
        {
            step.Add(NavEventKind::KeyPresentDeactivate);
        }
        if (was.key_not_present && !now.key_not_present)
        {
            step.Add(NavEventKind::KeyNotPresentDeactivate);
        }
        if (was.lock && !now.lock)
        {
            step.Add(NavEventKind::LockDisengagedDeactivate);
        }
    }

    static Transition Request(PanelId panel, NavStep &step) noexcept
    {
        step.Add(NavEventKind::Request, panel);
        return {Kind::Load, panel};
    }

    static Transition RequestOverride(const DisplayRequest &request, NavStep &step) noexcept
    {
        if (request.panel == OverridePanel::Key)
        {
            step.Add(request.key == KeyState::Present ? NavEventKind::KeyPresentActivate
                                                      : NavEventKind::KeyNotPresentActivate);
            return Request(PanelId::Key, step);
        }
        if (request.panel == OverridePanel::Lock)
        {
            step.Add(NavEventKind::LockEngagedActivate);
            return Request(PanelId::Lock, step);
        }
        return {};
    }

    Transition RequestRestoration() const noexcept
    {
        return {Kind::Restore, user_panel_};
    }

    /// Errors do not count here: the error panel forces the Error theme itself when it loads, and this runs only
    /// while the error panel is not shown or is being left
    void ApplyTheme(const VehicleInputs &vehicle, NavStep &step) noexcept
    {
        if (vehicle.lights != applied_lights_)
        {
            applied_lights_ = vehicle.lights;
            step.Add(vehicle.lights ? NavEventKind::LightsOn : NavEventKind::LightsOff);
        }
        step.Add(NavEventKind::ApplyTheme, PanelId::Oil, EffectiveTheme(ResolveDisplay(vehicle, false), vehicle));
    }

    void Perform(const Transition &transition, NavStep &step) noexcept
    {
        switch (transition.kind)
        {
            case Kind::Load:
                Load(transition.panel, step);
                break;
            case Kind::Restore:
                Restore(step);
                break;
            case Kind::None:
                break;
        }
    }

    void Restore(NavStep &step) noexcept
    {
        // The error panel is going away, so errors do not count. The lights theme replaces Error before the next
        // panel loads
        applied_ = ResolveDisplay(vehicle_, false);
        key_ = applied_.key;
        ApplyTheme(vehicle_, step);

        if (applied_.panel != OverridePanel::None)
        {
            const Transition transition = RequestOverride(applied_, step);
            step.Add(NavEventKind::ActiveTriggerFound);
            Perform(transition, step);
            return;
        }

        // Restoration is always direct: the splash is only shown at startup
        step.Add(NavEventKind::RestoringToUserPanel, user_panel_);
        Load(user_panel_, step);
    }

    void Load(PanelId panel, NavStep &step) noexcept
    {
        current_ = panel;
        step.load = true;
        step.panel = panel;
        step.key = key_;
    }

    PanelId current_ = PanelId::Splash;
    PanelId user_panel_ = PanelId::Oil;
    PanelId splash_target_ = PanelId::Oil;
    NavIntent intent_ = NavIntent::None;

    VehicleInputs vehicle_{}; ///< Lines last acted on: held while the splash runs and the error panel is shown
    DisplayRequest applied_{OverridePanel::None, KeyState::Inactive};
    KeyState key_ = KeyState::Inactive; ///< What the key panel shows
    bool applied_lights_ = false;       ///< Lights state the theme was last set for (Day at start)
};
} // namespace clarity::core
