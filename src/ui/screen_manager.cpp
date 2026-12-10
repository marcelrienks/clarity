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
using clarity::core::NavEvent;
using clarity::core::NavEventKind;
using clarity::core::PanelId;

/// The panel names the log lines (and the Wokwi scenario) use; unused when release builds compile the logs out
[[maybe_unused]] const char *PanelName(PanelId panel)
{
    switch (panel)
    {
        case PanelId::Splash:
            return panel_names::SPLASH;
        case PanelId::Config:
            return panel_names::CONFIG;
        case PanelId::Error:
            return panel_names::ERROR;
        case PanelId::Key:
            return panel_names::KEY;
        case PanelId::Lock:
            return panel_names::LOCK;
        case PanelId::Oil:
        case PanelId::Readout:
        case PanelId::Pressure:
        case PanelId::Temperature:
        case PanelId::WarmUp:
        case PanelId::Session:
        case PanelId::Stopwatch:
        case PanelId::LapTimer:
            // Oil, and the v2.1 screens: they have no panel yet and are never loaded (core::IMPLEMENTED)
            break;
    }
    return panel_names::OIL;
}
} // namespace

ScreenManager::ScreenManager(clarity::core::ErrorLog &errors, Theme &theme, SettingsService &settings)
    : theme_(theme), settings_(settings), config_(settings), error_(errors)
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
    const PanelId user_panel = settings_.Get().default_panel;
    log_i("ScreenManager: user panel is '%s'", PanelName(user_panel));

    Execute(navigator_.Begin(vehicle, user_panel, settings_.Get().show_splash));
}

void ScreenManager::OnButton(clarity::core::ButtonEvent event)
{
    if (event != clarity::core::ButtonEvent::Short && event != clarity::core::ButtonEvent::Long)
    {
        return;
    }

    if (!active_)
    {
        log_w("No active panel for button action");
        return;
    }

    navigator_.OnIntent(active_->OnButton(event));
}

void ScreenManager::Apply(const clarity::core::VehicleInputs &vehicle, bool errors_active)
{
    // The navigator decides; at most one transition per pass (see core::Navigator for the rules)
    Execute(navigator_.Step(vehicle, errors_active, PanelFinished()));
}

void ScreenManager::Update(uint32_t now, const clarity::core::OilReadings &readings)
{
    oil_.SetReadings(readings);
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

/// Performs what the navigator decided: its events in order (logs and theme), then the panel load
void ScreenManager::Execute(const clarity::core::NavStep &step)
{
    for (size_t i = 0; i < step.count; ++i)
    {
        Handle(step.events[i]);
    }
    if (step.load)
    {
        Load(step.panel, step.key);
    }
}

/// One navigator event. The log lines are the `[T]` strings the Wokwi scenarios wait for
void ScreenManager::Handle(const NavEvent &event)
{
    // NOLINTBEGIN(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
    switch (event.kind)
    {
        case NavEventKind::Request:
            log_t(test_events::PANEL_TRANSITION_REQUESTED, PanelName(event.panel));
            break;
        case NavEventKind::LightsOn:
            log_t(test_events::LIGHTS_ON);
            break;
        case NavEventKind::LightsOff:
            log_t(test_events::LIGHTS_OFF);
            break;
        case NavEventKind::ApplyTheme:
            // Does nothing if the theme is unchanged. The error panel sets the Error theme itself in Load()
            theme_.Apply(event.theme);
            break;
        case NavEventKind::KeyPresentActivate:
            log_t(test_events::OVERRIDE_KEY_PRESENT);
            break;
        case NavEventKind::KeyNotPresentActivate:
            log_t(test_events::OVERRIDE_KEY_NOT_PRESENT);
            break;
        case NavEventKind::LockEngagedActivate:
            log_t(test_events::OVERRIDE_LOCK);
            break;
        case NavEventKind::KeyPresentDeactivate:
            log_t(test_events::OVERRIDE_CLEARED_KEY_PRESENT);
            break;
        case NavEventKind::KeyNotPresentDeactivate:
            log_t(test_events::OVERRIDE_CLEARED_KEY_NOT_PRESENT);
            break;
        case NavEventKind::LockDisengagedDeactivate:
            log_t(test_events::OVERRIDE_CLEARED_LOCK);
            break;
        case NavEventKind::ErrorOccurred:
            log_t(test_events::OVERRIDE_ERROR);
            break;
        case NavEventKind::ActiveTriggerFound:
            log_t(test_events::RESTORE_OVERRIDE_STILL_ACTIVE);
            break;
        case NavEventKind::RestoringToUserPanel:
            log_t(test_events::RESTORE_TO, PanelName(event.panel));
            break;
    }
    // NOLINTEND(bugprone-branch-clone)
}

void ScreenManager::Load(PanelId panel, clarity::core::KeyState key)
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
            key_.SetState(key);
        }
        log_t(test_events::PANEL_LOADED, PanelName(panel));
        return;
    }

    // Swap order: the previous panel is exited only once the new screen is the active one
    Panel *previous = std::exchange(active_, &next);

    if (panel == PanelId::Key)
    {
        key_.SetState(key);
    }
    next.Enter(theme_);
    log_t(test_events::PANEL_LOADED, PanelName(panel));

    if (previous)
    {
        previous->Exit();
    }
}

void ScreenManager::ApplySettings(const clarity::core::Settings &settings)
{
    oil_.ApplySettings(settings);
    splash_.SetDurationMs(settings.splash_ms);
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
        case PanelId::Readout:
        case PanelId::Pressure:
        case PanelId::Temperature:
        case PanelId::WarmUp:
        case PanelId::Session:
        case PanelId::Stopwatch:
        case PanelId::LapTimer:
            // Oil, and the v2.1 screens: they have no panel yet and are never loaded (core::IMPLEMENTED)
            break;
    }
    return oil_;
}

} // namespace clarity
