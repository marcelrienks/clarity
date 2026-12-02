#include "ui/screen_manager.h"

#include <cstring>
#include <string>
#include <utility>

#include "definitions/constants.h"
#include "ui/theme.h"
#include "utilities/logging.h"

namespace clarity
{

namespace
{
using clarity::core::DisplayRequest;
using clarity::core::OverridePanel;
using clarity::core::PanelId;

/// The panel names the log lines (and the Wokwi scenario) use; unused when release builds compile the logs out
[[maybe_unused]] const char *PanelName(PanelId panel)
{
    switch (panel)
    {
        case PanelId::Splash:
            return panel_names::SPLASH;
        case PanelId::Oil:
            return panel_names::OIL;
        case PanelId::Config:
            return panel_names::CONFIG;
        case PanelId::Error:
            return panel_names::ERROR;
        case PanelId::Key:
            return panel_names::KEY;
        case PanelId::Lock:
            return panel_names::LOCK;
    }
    return panel_names::OIL;
}

bool SameRequest(const DisplayRequest &a, const DisplayRequest &b)
{
    return a.panel == b.panel && a.key == b.key;
}

bool AnyOverrideDeactivated(const clarity::core::VehicleInputs &was, const clarity::core::VehicleInputs &now)
{
    return (was.key_present && !now.key_present) || (was.key_not_present && !now.key_not_present) ||
           (was.lock && !now.lock);
}

void LogDeactivated([[maybe_unused]] const clarity::core::VehicleInputs &was,
                    [[maybe_unused]] const clarity::core::VehicleInputs &now)
{
    if (was.key_present && !now.key_present)
    {
        log_t(test_events::KEYPRESENTDEACTIVATE_CHECKING_FOR_RESTORATION);
    }
    if (was.key_not_present && !now.key_not_present)
    {
        log_t(test_events::KEYNOTPRESENTDEACTIVATE_CHECKING_FOR_RESTORATION);
    }
    if (was.lock && !now.lock)
    {
        log_t(test_events::LOCKDISENGAGEDACTIVATE_CHECKING_FOR_RESTORATION);
    }
}
} // namespace

ScreenManager::ScreenManager(clarity::hal::BoardIo &gpio, clarity::core::ErrorLog &errors, Theme &theme,
                             SettingsService &settings)
    : theme_(theme), settings_(settings), oil_(gpio, errors), config_(settings), error_(errors)
{
}

ScreenManager::~ScreenManager()
{
    // The shown panel's LVGL tree goes with the screen manager
    if (active_)
    {
        active_->Exit();
    }
}

void ScreenManager::Begin(const clarity::core::VehicleInputs &vehicle)
{
    // Read once, after the settings are loaded: a changed default panel applies from the next boot
    user_panel_ = settings_.Get().defaultPanel;
    log_i("ScreenManager: user panel is '%s'", PanelName(user_panel_));

    vehicle_ = vehicle;
    ApplyTheme(vehicle_);

    applied_ = clarity::core::ResolveDisplay(vehicle_, false);
    key_state_ = applied_.key;
    if (applied_.panel != OverridePanel::None)
    {
        log_i("Override active at startup - skipping default panel load");
        Perform(RequestOverride(applied_));
        return;
    }

    const Transition transition = Request(user_panel_);

    if (!settings_.Get().showSplash)
    {
        Perform(transition);
        return;
    }

    log_i("Loading panel with splash transition: %s", PanelName(user_panel_));
    splash_target_ = user_panel_;
    Load(PanelId::Splash);
}

void ScreenManager::OnButton(clarity::core::ButtonEvent event)
{
    // NOLINTBEGIN(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
    if (event == clarity::core::ButtonEvent::Short)
    {
        log_t(test_events::SHORTPRESSACTIVATE_EXECUTING_SHORT_PRESS_ACTION);
        log_t(test_events::HANDLESHORTPRESS_CALLED);
    }
    else if (event == clarity::core::ButtonEvent::Long)
    {
        log_t(test_events::LONGPRESSACTIVATE_EXECUTING_LONG_PRESS_ACTION);
        log_t(test_events::HANDLELONGPRESS_CALLED);
    }
    else
    {
        return;
    }
    // NOLINTEND(bugprone-branch-clone)

    if (!active_)
    {
        log_w("No active panel for button action");
        return;
    }

    const clarity::core::NavIntent intent = active_->OnButton(event);
    if (intent != clarity::core::NavIntent::None)
    {
        intent_ = intent;
    }
}

void ScreenManager::Apply(const clarity::core::VehicleInputs &vehicle, bool errors_active)
{
    // At most one transition per pass. A later request replaces an earlier one: the splash completing, then the
    // button's intent, then the key and lock lines, then errors
    Transition next;

    key_state_ = clarity::core::ResolveDisplay(vehicle, false).key;

    // The splash defers every override (Q-06), including in the pass it finishes: they are acted on once its
    // target panel is loaded
    const bool splash_running = current_ == PanelId::Splash;
    if (splash_running && PanelFinished())
    {
        log_i("Splash panel completed - transitioning to target panel: %s", PanelName(splash_target_));
        next = Request(splash_target_);
    }

    switch (std::exchange(intent_, clarity::core::NavIntent::None))
    {
        case clarity::core::NavIntent::OpenConfig:
            next = Request(PanelId::Config);
            break;
        case clarity::core::NavIntent::ExitConfig:
            next = Request(user_panel_);
            break;
        case clarity::core::NavIntent::ClearErrors:
            // The error panel has cleared the errors
            next = RequestRestoration();
            break;
        case clarity::core::NavIntent::None:
            break;
    }

    if (current_ == PanelId::Error)
    {
        // The error panel owns the screen and the Error theme: remember the lines, act on them at restoration
        vehicle_ = vehicle;
    }
    else
    {
        ApplyTheme(vehicle);

        if (!splash_running)
        {
            const DisplayRequest request = clarity::core::ResolveDisplay(vehicle, false);
            if (!SameRequest(request, applied_))
            {
                if (request.panel == OverridePanel::None)
                {
                    LogDeactivated(vehicle_, vehicle);
                    next = RequestRestoration();
                }
                else
                {
                    next = RequestOverride(request);
                }
                applied_ = request;
            }
            else if (request.panel != OverridePanel::None && AnyOverrideDeactivated(vehicle_, vehicle))
            {
                // An override line cleared while another still holds the screen: the old trigger handler
                // re-activated the remaining override (same panel, reloaded)
                next = RequestOverride(request);
            }
            vehicle_ = vehicle;
        }
    }

    // Any pending error, including a warning, brings up the error panel once the splash is done (2.6)
    if (!splash_running && errors_active && current_ != PanelId::Error)
    {
        log_t(test_events::ERROROCCURREDACTIVATE_LOADING_ERROR_PANEL);
        next = Request(PanelId::Error);
    }

    Perform(next);
}

void ScreenManager::Update(uint32_t now)
{
    // Every pass: a panel that animates skips its own updates until the animation ends
    if (active_)
    {
        active_->Update(now);
    }
}

bool ScreenManager::PanelFinished() const
{
    return active_ && active_->Finished();
}

ScreenManager::Transition ScreenManager::Request(PanelId panel) const
{
    log_t(test_events::PANEL_TRANSITION_REQUESTED, PanelName(panel));
    return {TransitionKind::Load, panel};
}

ScreenManager::Transition ScreenManager::RequestOverride(const DisplayRequest &request) const
{
    if (request.panel == OverridePanel::Key)
    {
        log_t(request.key == clarity::core::KeyState::Present ? test_events::KEY_PRESENT_ACTIVATE_LOADING_KEY_PANEL
                                                              : test_events::KEY_NOT_PRESENT_ACTIVATE_LOADING_KEY_PANEL);
        log_t(test_events::LOADPANEL_CALLED_FOR, panel_names::KEY);
        return Request(PanelId::Key);
    }
    if (request.panel == OverridePanel::Lock)
    {
        log_t(test_events::LOCKENGAGEDACTIVATE_LOADING_LOCK_PANEL);
        log_t(test_events::LOADPANEL_CALLED_FOR, panel_names::LOCK);
        return Request(PanelId::Lock);
    }
    return {};
}

ScreenManager::Transition ScreenManager::RequestRestoration() const
{
    log_t(test_events::CHECKRESTORATION_CALLED);
    return {TransitionKind::Restore, user_panel_};
}

void ScreenManager::ApplyTheme(const clarity::core::VehicleInputs &vehicle)
{
    if (vehicle.lights != applied_lights_)
    {
        applied_lights_ = vehicle.lights;
        // NOLINTNEXTLINE(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
        if (vehicle.lights)
        {
            log_t(test_events::LIGHTSONACTIVATE_SETTING_NIGHT_THEME);
        }
        else
        {
            log_t(test_events::LIGHTSOFFACTIVATE_SETTING_DAY_THEME);
        }
    }

    // Errors do not count here: Load() applies the Error theme with the error panel, and this runs only while
    // the error panel is not shown or is being left. Apply() does nothing if the theme is unchanged
    theme_.Apply(clarity::core::EffectiveTheme(clarity::core::ResolveDisplay(vehicle, false), vehicle));
}

void ScreenManager::Perform(const Transition &transition)
{
    switch (transition.kind)
    {
        case TransitionKind::Load:
            Load(transition.panel);
            break;
        case TransitionKind::Restore:
            Restore();
            break;
        case TransitionKind::None:
            break;
    }
}

void ScreenManager::Restore()
{
    // The error panel is going away, so errors do not count. The lights theme replaces Error before the next
    // panel loads
    applied_ = clarity::core::ResolveDisplay(vehicle_, false);
    key_state_ = applied_.key;
    ApplyTheme(vehicle_);

    if (applied_.panel != OverridePanel::None)
    {
        const Transition transition = RequestOverride(applied_);
        log_t(test_events::ACTIVE_TRIGGER_FOUND_AND_EXECUTED_SKIPPING_RESTORATION);
        Perform(transition);
        return;
    }

    // Restoration is always direct: the splash is only shown at startup
    log_t(test_events::NO_BLOCKING_INTERRUPTS_RESTORING_TO, PanelName(user_panel_));
    Load(user_panel_);
}

void ScreenManager::Load(PanelId panel)
{
    // The error panel forces the Error theme (EffectiveTheme); Restore() puts the lights theme back
    if (panel == PanelId::Error)
    {
        theme_.Apply(clarity::core::ThemeId::Error);
    }

    Panel &next = PanelFor(panel);

    if (&next == active_)
    {
        // A reload of the panel that is shown (key state change, lock line cleared and another still held):
        // recolour in place, a deleted active screen would leave LVGL without one
        if (panel == PanelId::Key)
        {
            key_.SetState(key_state_);
        }
        log_t(test_events::LOADED_SUCCESSFULLY, PanelName(panel));
        return;
    }

    // Swap order (A-05): the previous panel is exited only once the new screen is the active one
    Panel *previous = std::exchange(active_, &next);
    current_ = panel;

    if (panel == PanelId::Key)
    {
        key_.SetState(key_state_);
    }
    next.Enter(theme_);
    log_t(test_events::LOADED_SUCCESSFULLY, PanelName(panel));

    if (previous)
    {
        previous->Exit();
    }
}

void ScreenManager::ApplySettings(const clarity::core::Settings &settings)
{
    oil_.ApplySettings(settings);
    splash_.SetDurationMs(settings.splashMs);
}

Panel &ScreenManager::PanelFor(PanelId panel)
{
    switch (panel)
    {
        case PanelId::Splash:
            return splash_;
        case PanelId::Key:
            return key_;
        case PanelId::Lock:
            return lock_;
        case PanelId::Config:
            return config_;
        case PanelId::Error:
            return error_;
        case PanelId::Oil:
            break;
    }
    return oil_;
}

} // namespace clarity
