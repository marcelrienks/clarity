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
    : errors_(errors), theme_(theme), settings_(settings), config_(settings), error_(errors)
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

namespace
{
/// Cluster is the only mount until the Profile arrives (V-06), and Oil is forced in it: the screens are Oil, Config
constexpr clarity::core::ScreenMask EFFECTIVE_SCREENS = clarity::core::Effective(0, clarity::core::SCREEN_OIL);
} // namespace

void ScreenManager::Begin(const clarity::core::VehicleInputs &vehicle)
{
    const clarity::core::NavInputs in{clarity::core::Conditions{false, false, vehicle}, false};
    Execute(navigator_.Begin(in, EFFECTIVE_SCREENS, settings_.Get().show_splash), 0);
}

void ScreenManager::Apply(uint32_t now, const clarity::core::VehicleInputs &vehicle, clarity::core::ButtonEvent button,
                          Inputs &inputs)
{
    // The navigator decides; at most one transition per pass (see core::Navigator for the rules)
    const clarity::core::Press press{button, button == clarity::core::ButtonEvent::None ? 0 : inputs.PressStart()};
    const clarity::core::NavInputs in{clarity::core::Conditions{false, false, vehicle}, PanelFinished()};
    const clarity::core::NavStep step = navigator_.Step(in, errors_, press);

    if (step.cancel_press)
    {
        // A press in progress, or the one that completed in this pass and was dropped (Q-52, Q-58)
        const bool in_progress = inputs.CancelPress();
        if (in_progress || press.event != clarity::core::ButtonEvent::None)
        {
            log_t(test_events::BUTTON_CANCELLED);
        }
    }
    if (step.skip_splash)
    {
        splash_.Skip();
    }

    Execute(step, now);

    if (step.route_to_panel)
    {
        ScreenPanel *screen = ShownScreen();
        if (screen && screen->OnActiveButton(step.press, now) == clarity::core::ScreenAnswer::Deactivate)
        {
            Execute(navigator_.Deactivate(), now);
        }
    }

    // The error on screen starts its expiry clock (Q-56)
    const clarity::core::Shown &shown = navigator_.ShownNotification();
    if (shown.source == clarity::core::Source::Error)
    {
        errors_.MarkShown(shown.error_serial, now);
    }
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

/// The panel on screen when it is a screen (not the splash or a notification)
ScreenPanel *ScreenManager::ShownScreen()
{
    if (!clarity::core::IsScreen(navigator_.Current()))
    {
        return nullptr;
    }
    return static_cast<ScreenPanel *>(active_);
}

/// Performs what the navigator decided: its events in order (logs and theme), then the panel load
void ScreenManager::Execute(const clarity::core::NavStep &step, uint32_t now)
{
    for (size_t i = 0; i < step.count; ++i)
    {
        Handle(step.events[i], now);
    }
    if (step.load)
    {
        Load(step.panel, step.key, step.mode);
    }
}

/// One navigator event. The log lines are the `[T]` strings the Wokwi scenarios wait for
void ScreenManager::Handle(const NavEvent &event, [[maybe_unused]] uint32_t now)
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
            // Does nothing if the theme is unchanged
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
        case NavEventKind::ScreenNext:
            log_t(test_events::SCREEN_NEXT);
            break;
        case NavEventKind::ScreenActive:
            if (ScreenPanel *screen = ShownScreen())
            {
                screen->SetMode(clarity::core::ScreenMode::Active);
            }
            log_t(test_events::SCREEN_ACTIVE);
            break;
        case NavEventKind::ScreenView:
            if (ScreenPanel *screen = ShownScreen())
            {
                screen->SetMode(clarity::core::ScreenMode::View);
            }
            log_t(test_events::SCREEN_VIEW);
            break;
        case NavEventKind::ScreenNoActions:
            if (ScreenPanel *screen = ShownScreen())
            {
                screen->FlashNoActions(now);
            }
            log_t(test_events::SCREEN_NO_ACTIONS);
            break;
        case NavEventKind::Deactivated:
            // The screen is still the panel on screen: it stops what runs before the notification replaces it
            if (ScreenPanel *screen = ShownScreen())
            {
                screen->OnDeactivated(now);
                screen->SetMode(clarity::core::ScreenMode::View);
            }
            log_t(test_events::SCREEN_VIEW);
            break;
        case NavEventKind::OverrideDismissed:
            log_t(test_events::OVERRIDE_DISMISSED, clarity::core::ToString(event.panel));
            break;
        case NavEventKind::ErrorDismissed:
            log_t(test_events::ERRORPANEL_SHORT_PRESS, event.count);
            break;
        case NavEventKind::ErrorPanelLongPress:
            log_t(test_events::ERRORPANEL_LONG_PRESS);
            break;
        case NavEventKind::DismissedAll:
            log_t(test_events::NOTIFICATIONS_DISMISSED_ALL);
            break;
    }
    // NOLINTEND(bugprone-branch-clone)
}

void ScreenManager::Load(PanelId panel, clarity::core::KeyState key, clarity::core::ScreenMode mode)
{
    Panel &next = PanelFor(panel);

    if (&next == active_)
    {
        // A reload of the panel that is shown (key state change): recolour in place, a deleted active screen
        // would leave LVGL without one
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
    if (clarity::core::IsScreen(panel))
    {
        static_cast<ScreenPanel &>(next).SetMode(mode);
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
