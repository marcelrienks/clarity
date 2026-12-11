#include <unity.h>

#include "clarity/core/navigator.h"

#include "clarity/core/error_log.h"
#include "clarity/core/screen_set.h"

using namespace clarity::core;

void setUp()
{
}
void tearDown()
{
}

namespace
{
constexpr VehicleInputs kNone{false, false, false, false};
constexpr VehicleInputs kKeyPresent{true, false, false, false};
constexpr VehicleInputs kKeyNotPresent{false, true, false, false};
constexpr VehicleInputs kLock{false, false, true, false};
constexpr VehicleInputs kLights{false, false, false, true};
constexpr VehicleInputs kKeyAndLock{true, false, true, false};

constexpr Press kShort{ButtonEvent::Short, 100};
constexpr Press kLong{ButtonEvent::Long, 100};

bool Has(const NavStep &step, NavEventKind kind)
{
    for (size_t i = 0; i < step.count; ++i)
    {
        if (step.events[i].kind == kind)
        {
            return true;
        }
    }
    return false;
}

/// Index of the first event of this kind, or -1
int IndexOf(const NavStep &step, NavEventKind kind)
{
    for (size_t i = 0; i < step.count; ++i)
    {
        if (step.events[i].kind == kind)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int CountOf(const NavStep &step, NavEventKind kind)
{
    int n = 0;
    for (size_t i = 0; i < step.count; ++i)
    {
        n += step.events[i].kind == kind ? 1 : 0;
    }
    return n;
}

/// The theme of the last ApplyTheme event of a step
ThemeId LastTheme(const NavStep &step)
{
    ThemeId theme = ThemeId::Day;
    for (size_t i = 0; i < step.count; ++i)
    {
        if (step.events[i].kind == NavEventKind::ApplyTheme)
        {
            theme = step.events[i].theme;
        }
    }
    return theme;
}

void ExpectLoad(PanelId panel, const NavStep &step)
{
    TEST_ASSERT_TRUE(step.load);
    TEST_ASSERT_EQUAL(panel, step.panel);
}

void ExpectNoLoad(const NavStep &step)
{
    TEST_ASSERT_FALSE(step.load);
}

/// A navigator with the error log it reads. The mask is Oil, so the screen order is Oil, Config
struct Rig
{
    Navigator nav;
    ErrorLog errors;

    NavStep Begin(const VehicleInputs &vehicle, bool splash = false, ScreenMask mask = SCREEN_OIL)
    {
        return nav.Begin(NavInputs{Conditions{false, false, vehicle}, false}, mask, splash);
    }

    NavStep Pass(const VehicleInputs &vehicle, Press press = {}, bool splash_finished = false)
    {
        return nav.Step(NavInputs{Conditions{false, false, vehicle}, splash_finished}, errors, press);
    }

    NavStep Pass(const Conditions &conditions, Press press = {})
    {
        return nav.Step(NavInputs{conditions, false}, errors, press);
    }

    void ReportError(ErrorLevel level = ErrorLevel::Error, uint32_t now = 0)
    {
        errors.Report(now, level, Fault::DebugTest, "test", "detail");
    }
};

/// Past the splash and on the Oil screen, no lines active
Rig OnOil()
{
    Rig rig;
    ExpectLoad(PanelId::Oil, rig.Begin(kNone));
    return rig;
}

/// Oil, then a short press to Config (view mode)
Rig OnConfig()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Config, rig.Pass(kNone, kShort));
    return rig;
}

/// Config in active mode
Rig OnActiveConfig()
{
    Rig rig = OnConfig();
    rig.Pass(kNone, kLong);
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::Active);
    return rig;
}

/// Past the splash with the lock notification shown
Rig OnLock()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Lock, rig.Pass(kLock));
    return rig;
}

/// Past the splash with the error notification shown
Rig OnError(const VehicleInputs &vehicle = kNone)
{
    Rig rig;
    rig.Begin(vehicle);
    rig.ReportError();
    ExpectLoad(PanelId::Error, rig.Pass(vehicle));
    return rig;
}
} // namespace

// ---- Begin ----

void test_begin_shows_the_first_screen_directly_without_the_splash_setting()
{
    Rig rig;
    const NavStep s = rig.Begin(kNone);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Current());
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Screen());
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::Request));
}

void test_begin_with_splash_loads_the_splash_and_remembers_the_target()
{
    Rig rig;
    const NavStep s = rig.Begin(kNone, true);
    ExpectLoad(PanelId::Splash, s);
    TEST_ASSERT_EQUAL(PanelId::Splash, rig.nav.Current());
    // The request for the first screen is announced even though the splash is loaded first
    TEST_ASSERT_EQUAL(PanelId::Oil, s.events[IndexOf(s, NavEventKind::Request)].panel);

    // Splash still running: nothing happens
    ExpectNoLoad(rig.Pass(kNone));
    // Splash done: the target loads
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, {}, true));
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Current());
}

void test_begin_starts_on_the_first_screen_of_the_mask_and_on_config_when_none_is_enabled()
{
    Rig rig;
    ExpectLoad(PanelId::Config, rig.Begin(kNone, false, 0));
    TEST_ASSERT_EQUAL(PanelId::Config, rig.nav.Screen());
}

void test_boot_with_key_present_skips_the_splash_and_the_screen()
{
    Rig rig;
    const NavStep s = rig.Begin(kKeyPresent, true);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyPresentActivate));
    TEST_ASSERT_EQUAL(PanelId::Key, rig.nav.Current());
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::Key);
    // The notification is already shown: the next pass does nothing
    ExpectNoLoad(rig.Pass(kKeyPresent));
}

void test_boot_with_lock_skips_the_splash()
{
    Rig rig;
    ExpectLoad(PanelId::Lock, rig.Begin(kLock, true));
}

void test_boot_with_key_not_present_shows_the_red_key_panel()
{
    Rig rig;
    const NavStep s = rig.Begin(kKeyNotPresent, true);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_boot_with_lights_on_applies_night_before_the_first_panel()
{
    Rig rig;
    const NavStep s = rig.Begin(kLights);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    const int theme = IndexOf(s, NavEventKind::ApplyTheme);
    TEST_ASSERT_TRUE(theme >= 0);
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[theme].theme);
    TEST_ASSERT_TRUE(theme < IndexOf(s, NavEventKind::Request));
}

// ---- Notification priority ----

void test_key_present_wins_over_key_not_present_and_lock()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(VehicleInputs{true, true, true, false});
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
}

void test_key_not_present_wins_over_lock()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(VehicleInputs{false, true, true, false});
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_lock_loads_the_lock_panel()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(kLock);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockEngagedActivate));
    TEST_ASSERT_EQUAL(PanelId::Lock, rig.nav.Current());
}

void test_nothing_changes_nothing_loads()
{
    Rig rig = OnOil();
    for (int i = 0; i < 3; ++i)
    {
        const NavStep s = rig.Pass(kNone);
        ExpectNoLoad(s);
        TEST_ASSERT_FALSE(Has(s, NavEventKind::Request));
        TEST_ASSERT_FALSE(s.cancel_press);
    }
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Current());
}

void test_a_lower_priority_line_changing_under_a_higher_one_does_nothing()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyPresent));
    // Lock engages while the key is present: the key panel stays
    ExpectNoLoad(rig.Pass(kKeyAndLock));
}

void test_an_error_shows_over_key_and_lock()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Lock, rig.Pass(kLock));
    rig.ReportError();
    const NavStep s = rig.Pass(kLock);
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ErrorOccurred));
}

void test_the_oil_alarms_come_before_errors_key_and_lock()
{
    Rig rig = OnOil();
    rig.ReportError();
    Conditions c{false, false, kKeyAndLock};
    rig.Pass(c);
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::Error);
    c.oil_temperature_high = true;
    rig.Pass(c);
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::OilTemperature);
    c.oil_pressure_low = true;
    rig.Pass(c);
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::OilPressure);
}

// ---- Key state change, restoration ----

void test_key_state_change_reloads_the_key_panel_with_the_new_state()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyPresent));
    const NavStep s = rig.Pass(kKeyNotPresent);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyNotPresentActivate));
}

void test_last_notification_clearing_restores_the_screen()
{
    Rig rig = OnLock();
    const NavStep s = rig.Pass(kNone);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockDisengagedDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Current());
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::None);
}

void test_clearing_the_key_while_the_lock_holds_shows_the_lock_panel()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyAndLock));
    const NavStep s = rig.Pass(kLock);
    ExpectLoad(PanelId::Lock, s);
    // The line clears are only noted when no key or lock line is left
    TEST_ASSERT_FALSE(Has(s, NavEventKind::KeyPresentDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockEngagedActivate));
    // The notification behind the one that left shows
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ActiveTriggerFound));
}

void test_an_arriving_higher_priority_notification_is_not_an_active_trigger_find()
{
    Rig rig = OnLock();
    rig.ReportError();
    const NavStep s = rig.Pass(kLock);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ActiveTriggerFound));
}

void test_an_unchanged_notification_set_does_not_reload()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyAndLock));
    ExpectNoLoad(rig.Pass(kKeyAndLock));
}

// ---- Splash ----

void test_notifications_wait_for_the_splash_including_the_pass_it_finishes()
{
    Rig rig;
    rig.Begin(kNone, true);
    // Lock engages during the splash: deferred
    ExpectNoLoad(rig.Pass(kLock));
    ExpectNoLoad(rig.Pass(kLock));
    // The splash finishes: its target loads, not the lock panel
    ExpectLoad(PanelId::Oil, rig.Pass(kLock, {}, true));
    // The next pass shows the lock notification
    ExpectLoad(PanelId::Lock, rig.Pass(kLock));
}

void test_errors_wait_for_the_splash_too()
{
    Rig rig;
    rig.Begin(kNone, true);
    rig.ReportError();
    ExpectNoLoad(rig.Pass(kNone));
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, {}, true));
    ExpectLoad(PanelId::Error, rig.Pass(kNone));
}

void test_a_short_press_skipping_the_splash_loads_the_target_in_that_pass()
{
    Rig rig;
    rig.Begin(kNone, true);
    // Q-08: the shell skips the splash and the target loads in that very pass
    const NavStep s = rig.Pass(kNone, kShort);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(s.skip_splash);
    TEST_ASSERT_FALSE(s.cancel_press);
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Current());
}

void test_a_long_press_on_the_splash_is_ignored()
{
    Rig rig;
    rig.Begin(kNone, true);
    const NavStep s = rig.Pass(kNone, kLong);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(s.skip_splash);
    TEST_ASSERT_FALSE(s.cancel_press);
    TEST_ASSERT_FALSE(s.route_to_panel);
    TEST_ASSERT_EQUAL(PanelId::Splash, rig.nav.Current());
}

void test_the_splash_ending_by_itself_cancels_the_press_in_progress()
{
    Rig rig;
    rig.Begin(kNone, true);
    const NavStep s = rig.Pass(kNone, {}, true);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(s.skip_splash);
}

void test_a_press_completing_as_the_splash_ends_is_dropped()
{
    Rig rig;
    rig.Begin(kNone, true);
    const NavStep s = rig.Pass(kNone, kShort, true);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(s.skip_splash);
    TEST_ASSERT_FALSE(s.route_to_panel);
}

void test_splash_finished_is_ignored_after_the_splash()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(kNone, {}, true);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(s.cancel_press);
}

void test_lights_during_the_splash_change_the_theme_but_not_the_panel()
{
    Rig rig;
    rig.Begin(kNone, true);
    const NavStep s = rig.Pass(kLights);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[IndexOf(s, NavEventKind::ApplyTheme)].theme);
}

// ---- Screens, modes and the button ----

void test_a_short_press_moves_to_the_next_screen_and_wraps()
{
    Rig rig = OnOil();
    NavStep s = rig.Pass(kNone, kShort);
    ExpectLoad(PanelId::Config, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ScreenNext));
    TEST_ASSERT_EQUAL(PanelId::Config, s.events[IndexOf(s, NavEventKind::ScreenNext)].panel);
    TEST_ASSERT_TRUE(IndexOf(s, NavEventKind::ScreenNext) < IndexOf(s, NavEventKind::Request));
    TEST_ASSERT_TRUE(s.mode == ScreenMode::View);
    TEST_ASSERT_EQUAL(PanelId::Config, rig.nav.Screen());

    s = rig.Pass(kNone, kShort); // Config is last: back to the first
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ScreenNext));
}

void test_a_short_press_with_one_screen_does_nothing()
{
    Rig rig;
    rig.Begin(kNone, false, 0); // Config alone
    const NavStep s = rig.Pass(kNone, kShort);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenNext));
    TEST_ASSERT_FALSE(s.cancel_press);
}

void test_a_long_press_on_oil_flashes_no_actions_and_changes_nothing()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(kNone, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ScreenNoActions));
    TEST_ASSERT_TRUE(s.flash_no_actions);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(s.route_to_panel);
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
    TEST_ASSERT_FALSE(HasActions(PanelId::Oil));
}

void test_a_long_press_on_config_activates_it_without_a_reload()
{
    Rig rig = OnConfig();
    const NavStep s = rig.Pass(kNone, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ScreenActive));
    TEST_ASSERT_TRUE(s.mode == ScreenMode::Active);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(s.route_to_panel); // the activating press is the navigator's
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::Active);
}

void test_presses_on_an_active_screen_go_to_the_panel_with_their_start_time()
{
    Rig rig = OnActiveConfig();
    NavStep s = rig.Pass(kNone, Press{ButtonEvent::Short, 777});
    TEST_ASSERT_TRUE(s.route_to_panel);
    TEST_ASSERT_EQUAL(ButtonEvent::Short, s.press.event);
    TEST_ASSERT_EQUAL_UINT32(777, s.press.started_at);
    ExpectNoLoad(s);

    s = rig.Pass(kNone, kLong);
    TEST_ASSERT_TRUE(s.route_to_panel);
    TEST_ASSERT_EQUAL(ButtonEvent::Long, s.press.event);
}

void test_deactivate_returns_the_screen_to_view_mode_without_a_reload()
{
    Rig rig = OnActiveConfig();
    const NavStep s = rig.nav.Deactivate();
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ScreenView));
    TEST_ASSERT_TRUE(s.mode == ScreenMode::View);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
    // The next short press goes to the next screen
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, kShort));
}

void test_deactivate_does_nothing_in_view_mode()
{
    Rig rig = OnConfig();
    const NavStep s = rig.nav.Deactivate();
    TEST_ASSERT_EQUAL(0, static_cast<int>(s.count));
}

void test_a_mask_change_applies_to_the_next_short_press_without_a_load()
{
    Rig rig = OnConfig();
    rig.nav.SetScreens(0); // Config alone
    ExpectNoLoad(rig.Pass(kNone));
    ExpectNoLoad(rig.Pass(kNone, kShort)); // the only screen
    rig.nav.SetScreens(SCREEN_OIL);
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, kShort));
}

// ---- Notifications over screens ----

void test_a_notification_over_an_active_screen_deactivates_it()
{
    Rig rig = OnActiveConfig();
    const NavStep s = rig.Pass(kLock);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::Deactivated));
    TEST_ASSERT_TRUE(IndexOf(s, NavEventKind::Deactivated) < IndexOf(s, NavEventKind::LockEngagedActivate));
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
    TEST_ASSERT_EQUAL(PanelId::Config, rig.nav.Screen());
}

void test_an_error_over_an_active_screen_deactivates_it()
{
    Rig rig = OnActiveConfig();
    rig.ReportError(ErrorLevel::Warning);
    const NavStep s = rig.Pass(kNone);
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::Deactivated));
}

void test_the_screen_returns_in_view_mode_when_the_notification_clears()
{
    Rig rig = OnActiveConfig();
    rig.Pass(kLock);
    const NavStep s = rig.Pass(kNone);
    ExpectLoad(PanelId::Config, s); // the current screen, not the first
    TEST_ASSERT_TRUE(s.mode == ScreenMode::View);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_EQUAL(PanelId::Config, s.events[IndexOf(s, NavEventKind::RestoringToUserPanel)].panel);
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
}

void test_a_screen_in_view_mode_keeps_its_mode_under_a_notification()
{
    Rig rig = OnConfig();
    const NavStep s = rig.Pass(kLock);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::Deactivated));
}

// ---- Error notification ----

void test_the_error_panel_loads_once_while_errors_stay()
{
    Rig rig = OnError();
    ExpectNoLoad(rig.Pass(kNone));
    ExpectNoLoad(rig.Pass(kNone));
}

void test_errors_expiring_while_shown_restore_the_screen()
{
    Rig rig = OnError();
    rig.errors.MarkShown(rig.errors.At(rig.errors.Top()).serial, 1000);
    rig.errors.Expire(1000 + ErrorLog::ERROR_EXPIRY_MS);
    TEST_ASSERT_EQUAL(0, static_cast<int>(rig.errors.Count()));
    const NavStep s = rig.Pass(kNone);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_TRUE(s.cancel_press); // nobody pressed: the change is not the press's
}

void test_a_short_press_removes_the_shown_error_and_restores_the_screen()
{
    Rig rig = OnError();
    const NavStep s = rig.Pass(kNone, kShort);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ErrorDismissed));
    TEST_ASSERT_EQUAL(1, static_cast<int>(s.events[IndexOf(s, NavEventKind::ErrorDismissed)].count));
    TEST_ASSERT_FALSE(s.cancel_press); // caused by the press
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_EQUAL(0, static_cast<int>(rig.errors.Count()));
}

void test_a_short_press_with_more_errors_shows_the_next_without_a_load()
{
    Rig rig = OnError();
    rig.ReportError(ErrorLevel::Warning);
    ExpectNoLoad(rig.Pass(kNone)); // a warning behind the error
    const NavStep s = rig.Pass(kNone, kShort);
    TEST_ASSERT_EQUAL(2, static_cast<int>(s.events[IndexOf(s, NavEventKind::ErrorDismissed)].count));
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(s.cancel_press);
    TEST_ASSERT_EQUAL(1, static_cast<int>(rig.errors.Count()));
    TEST_ASSERT_EQUAL(static_cast<int>(rig.errors.At(rig.errors.Top()).serial),
                      static_cast<int>(rig.nav.ShownNotification().error_serial));
}

void test_a_short_press_removes_a_critical_error_too()
{
    Rig rig;
    rig.Begin(kNone);
    rig.ReportError(ErrorLevel::Critical);
    ExpectLoad(PanelId::Error, rig.Pass(kNone));
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, kShort));
    TEST_ASSERT_EQUAL(0, static_cast<int>(rig.errors.Count()));
}

void test_a_long_press_on_the_error_panel_clears_all_and_dismisses_key_and_lock()
{
    Rig rig = OnError(kKeyAndLock);
    rig.ReportError(ErrorLevel::Warning);
    rig.Pass(kKeyAndLock);
    const NavStep s = rig.Pass(kKeyAndLock, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ErrorPanelLongPress));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::DismissedAll));
    TEST_ASSERT_TRUE(IndexOf(s, NavEventKind::ErrorPanelLongPress) < IndexOf(s, NavEventKind::DismissedAll));
    // v2 restored to the still active key; now the current screen shows
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_FALSE(s.cancel_press);
    TEST_ASSERT_EQUAL(0, static_cast<int>(rig.errors.Count()));
    ExpectNoLoad(rig.Pass(kKeyAndLock));
}

void test_the_error_over_a_key_notification_restores_it_when_dismissed()
{
    Rig rig = OnLock();
    rig.ReportError();
    ExpectLoad(PanelId::Error, rig.Pass(kLock));
    const NavStep s = rig.Pass(kLock, kShort);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ActiveTriggerFound));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockEngagedActivate));
    ExpectNoLoad(rig.Pass(kLock));
}

void test_a_line_cleared_during_the_error_panel_is_not_restored()
{
    Rig rig = OnLock();
    rig.ReportError();
    rig.Pass(kLock); // Error shown
    rig.Pass(kNone); // lock clears behind it
    ExpectLoad(PanelId::Oil, rig.Pass(kNone, kShort));
}

void test_a_more_severe_error_replaces_the_shown_one_without_a_load()
{
    Rig rig = OnOil();
    rig.ReportError(ErrorLevel::Warning);
    rig.Pass(kNone);
    rig.ReportError(ErrorLevel::Critical);
    const NavStep s = rig.Pass(kNone);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(s.cancel_press);
}

void test_the_error_theme_applies_every_pass_while_an_error_shows()
{
    Rig rig = OnError();
    const NavStep s = rig.Pass(kKeyPresent);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::KeyPresentActivate)); // the key is behind the error
    TEST_ASSERT_EQUAL(ThemeId::Error, LastTheme(s));
}

void test_the_lights_theme_is_restored_when_the_error_is_dismissed()
{
    Rig rig = OnError();
    NavStep s = rig.Pass(kLights);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn)); // the lines are acted on while the error shows
    TEST_ASSERT_EQUAL(ThemeId::Error, LastTheme(s));
    s = rig.Pass(kLights, kShort);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_EQUAL(ThemeId::Night, LastTheme(s));
    TEST_ASSERT_TRUE(IndexOf(s, NavEventKind::ApplyTheme) < IndexOf(s, NavEventKind::RestoringToUserPanel));
}

// ---- Key and Lock ----

void test_a_short_press_dismisses_the_lock_and_restores_the_screen()
{
    Rig rig = OnLock();
    const NavStep s = rig.Pass(kLock, kShort);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::OverrideDismissed));
    TEST_ASSERT_EQUAL(PanelId::Lock, s.events[IndexOf(s, NavEventKind::OverrideDismissed)].panel);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_FALSE(s.cancel_press);
    // Dismissed while the line holds: nothing comes back
    ExpectNoLoad(rig.Pass(kLock));
    ExpectNoLoad(rig.Pass(kLock));
}

void test_a_dismissed_lock_comes_back_after_the_line_goes_off_and_on()
{
    Rig rig = OnLock();
    rig.Pass(kLock, kShort);
    rig.Pass(kNone);
    ExpectLoad(PanelId::Lock, rig.Pass(kLock));
}

void test_a_dismissed_key_comes_back_on_a_key_state_change()
{
    Rig rig = OnOil();
    rig.Pass(kKeyPresent);
    const NavStep dismissed = rig.Pass(kKeyPresent, kShort);
    TEST_ASSERT_TRUE(Has(dismissed, NavEventKind::OverrideDismissed));
    ExpectNoLoad(rig.Pass(kKeyPresent));
    const NavStep s = rig.Pass(kKeyNotPresent);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_a_notification_that_becomes_active_while_another_is_dismissed_shows()
{
    Rig rig = OnOil();
    rig.Pass(kKeyPresent);
    rig.Pass(kKeyPresent, kShort); // Key dismissed
    ExpectLoad(PanelId::Lock, rig.Pass(kKeyAndLock));
}

void test_a_short_press_on_key_with_a_lock_behind_shows_the_lock()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyAndLock));
    const NavStep s = rig.Pass(kKeyAndLock, kShort);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ActiveTriggerFound));
}

void test_a_long_press_dismisses_every_notification()
{
    Rig rig = OnOil();
    ExpectLoad(PanelId::Key, rig.Pass(kKeyAndLock));
    const NavStep s = rig.Pass(kKeyAndLock, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::DismissedAll));
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ErrorPanelLongPress));
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_FALSE(s.cancel_press);
    ExpectNoLoad(rig.Pass(kKeyAndLock));
}

void test_a_long_press_on_a_lock_dismisses_all()
{
    Rig rig = OnLock();
    const NavStep s = rig.Pass(kLock, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::DismissedAll));
    ExpectLoad(PanelId::Oil, s);
}

void test_a_long_press_on_an_oil_alarm_dismisses_all_and_a_short_press_one()
{
    Rig rig = OnOil();
    Conditions c{true, true, kLock};
    rig.Pass(c);
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::OilPressure);
    rig.Pass(c, kShort);
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::OilTemperature);
    const NavStep s = rig.Pass(c, kLong);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::DismissedAll));
    TEST_ASSERT_TRUE(rig.nav.ShownNotification().source == Source::None);
}

// ---- A press acts only on what was shown when it started (Q-52, Q-58) ----

void test_a_press_in_progress_when_a_notification_shows_is_cancelled()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(kLock);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(s.cancel_press); // the shell cancels the press in progress
}

void test_a_press_completing_as_a_notification_shows_does_nothing_on_the_screen()
{
    Rig rig = OnOil();
    const NavStep s = rig.Pass(kLock, kShort);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenNext));
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Screen());
}

void test_a_long_press_completing_as_a_notification_shows_does_not_activate_the_screen()
{
    Rig rig = OnConfig();
    const NavStep s = rig.Pass(kLock, kLong);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenActive));
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
}

void test_a_press_completing_as_a_notification_shows_does_not_reach_an_active_screen()
{
    Rig rig = OnActiveConfig();
    const NavStep s = rig.Pass(kLock, kShort);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(s.route_to_panel);
}

void test_a_press_completing_as_a_notification_shows_does_not_dismiss_the_one_below()
{
    Rig rig = OnLock();
    rig.ReportError();
    const NavStep s = rig.Pass(kLock, kShort); // the error shows over the lock in this pass
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::OverrideDismissed));
    TEST_ASSERT_EQUAL(1, static_cast<int>(rig.errors.Count()));
}

void test_a_press_completing_as_the_shown_notification_clears_does_not_reach_the_screen()
{
    Rig rig = OnLock();
    const NavStep s = rig.Pass(kNone, kShort);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenNext));
    TEST_ASSERT_EQUAL(PanelId::Oil, rig.nav.Screen());
}

void test_a_long_press_on_a_notification_that_clears_does_not_activate_the_screen_below()
{
    Rig rig = OnConfig();
    rig.Pass(kLock);
    const NavStep s = rig.Pass(kNone, kLong);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenActive));
    TEST_ASSERT_TRUE(rig.nav.Mode() == ScreenMode::View);
}

void test_a_press_completing_as_the_shown_error_expires_is_dropped()
{
    Rig rig = OnError();
    rig.errors.MarkShown(rig.errors.At(rig.errors.Top()).serial, 0);
    rig.errors.Expire(ErrorLog::ERROR_EXPIRY_MS);
    const NavStep s = rig.Pass(kNone, kShort);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ScreenNext));
}

void test_a_press_completing_as_the_shown_error_is_replaced_is_dropped()
{
    Rig rig = OnError();
    // The shown entry expires while a second one waits behind it: the notification is replaced
    rig.ReportError(ErrorLevel::Warning);
    rig.Pass(kNone);
    rig.errors.MarkShown(rig.errors.At(rig.errors.Top()).serial, 0);
    rig.errors.Expire(ErrorLog::ERROR_EXPIRY_MS);
    TEST_ASSERT_EQUAL(1, static_cast<int>(rig.errors.Count()));
    const NavStep s = rig.Pass(kNone, kShort);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ErrorDismissed));
    TEST_ASSERT_EQUAL(1, static_cast<int>(rig.errors.Count())); // the replacing entry was not dismissed
}

void test_a_press_completing_on_a_key_state_change_is_dropped()
{
    Rig rig = OnOil();
    rig.Pass(kKeyPresent);
    const NavStep s = rig.Pass(kKeyNotPresent, kShort);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_TRUE(s.cancel_press);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::OverrideDismissed));
    // The key notification is still up: the next press dismisses it
    TEST_ASSERT_TRUE(Has(rig.Pass(kKeyNotPresent, kShort), NavEventKind::OverrideDismissed));
}

void test_a_dismiss_does_not_cancel_the_next_press()
{
    Rig rig = OnOil();
    rig.Pass(kLock);
    const NavStep dismissed = rig.Pass(kLock, kShort);
    TEST_ASSERT_FALSE(dismissed.cancel_press);
    ExpectLoad(PanelId::Oil, dismissed);
    const NavStep next = rig.Pass(kLock, kShort);
    TEST_ASSERT_FALSE(next.cancel_press);
    ExpectLoad(PanelId::Config, next); // the press acts on the screen
}

void test_a_screen_change_by_a_press_does_not_cancel_anything()
{
    Rig rig = OnOil();
    TEST_ASSERT_FALSE(rig.Pass(kNone, kShort).cancel_press);
    TEST_ASSERT_FALSE(rig.Pass(kNone, kLong).cancel_press);
    TEST_ASSERT_FALSE(rig.Pass(kNone, kShort).cancel_press);
}

// ---- One transition per pass ----

void test_at_most_one_load_per_pass_and_the_notification_wins_over_the_press()
{
    Rig rig = OnOil();
    rig.ReportError();
    const NavStep s = rig.Pass(kLock, kShort);
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_EQUAL(1, CountOf(s, NavEventKind::Request));
}

void test_events_keep_the_order_they_were_decided_in()
{
    Rig rig = OnActiveConfig();
    rig.ReportError();
    const NavStep s = rig.Pass(VehicleInputs{false, false, true, true});
    // lights and theme, then the deactivation, then the error
    const int lights = IndexOf(s, NavEventKind::LightsOn);
    const int theme = IndexOf(s, NavEventKind::ApplyTheme);
    const int deactivated = IndexOf(s, NavEventKind::Deactivated);
    const int error = IndexOf(s, NavEventKind::ErrorOccurred);
    TEST_ASSERT_TRUE(lights >= 0);
    TEST_ASSERT_TRUE(lights < theme);
    TEST_ASSERT_TRUE(theme < deactivated);
    TEST_ASSERT_TRUE(deactivated < error);
    TEST_ASSERT_EQUAL(ThemeId::Error, s.events[theme].theme);
}

void test_the_busiest_pass_fits_in_the_event_buffer()
{
    // Key present and lock shown, then every line changes at once with the screen to restore
    Rig rig = OnOil();
    rig.Pass(VehicleInputs{true, true, true, true});
    const NavStep s = rig.Pass(kNone, kShort);
    TEST_ASSERT_TRUE(s.count < NavStep::MAX_EVENTS);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyPresentDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyNotPresentDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockDisengagedDeactivate));
}

// ---- Theme ----

void test_theme_follows_the_lights_line()
{
    Rig rig = OnOil();
    NavStep s = rig.Pass(kLights);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    TEST_ASSERT_EQUAL(ThemeId::Night, LastTheme(s));

    s = rig.Pass(kLights);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::LightsOn)); // the change is announced once
    TEST_ASSERT_EQUAL(ThemeId::Night, LastTheme(s));

    s = rig.Pass(kNone);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOff));
    TEST_ASSERT_EQUAL(ThemeId::Day, LastTheme(s));
}

void test_the_theme_follows_the_lights_while_config_is_active()
{
    Rig rig = OnActiveConfig();
    const NavStep s = rig.Pass(kLights);
    ExpectNoLoad(s);
    TEST_ASSERT_EQUAL(ThemeId::Night, LastTheme(s));
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_begin_shows_the_first_screen_directly_without_the_splash_setting);
    RUN_TEST(test_begin_with_splash_loads_the_splash_and_remembers_the_target);
    RUN_TEST(test_begin_starts_on_the_first_screen_of_the_mask_and_on_config_when_none_is_enabled);
    RUN_TEST(test_boot_with_key_present_skips_the_splash_and_the_screen);
    RUN_TEST(test_boot_with_lock_skips_the_splash);
    RUN_TEST(test_boot_with_key_not_present_shows_the_red_key_panel);
    RUN_TEST(test_boot_with_lights_on_applies_night_before_the_first_panel);
    RUN_TEST(test_key_present_wins_over_key_not_present_and_lock);
    RUN_TEST(test_key_not_present_wins_over_lock);
    RUN_TEST(test_lock_loads_the_lock_panel);
    RUN_TEST(test_nothing_changes_nothing_loads);
    RUN_TEST(test_a_lower_priority_line_changing_under_a_higher_one_does_nothing);
    RUN_TEST(test_an_error_shows_over_key_and_lock);
    RUN_TEST(test_the_oil_alarms_come_before_errors_key_and_lock);
    RUN_TEST(test_key_state_change_reloads_the_key_panel_with_the_new_state);
    RUN_TEST(test_last_notification_clearing_restores_the_screen);
    RUN_TEST(test_clearing_the_key_while_the_lock_holds_shows_the_lock_panel);
    RUN_TEST(test_an_arriving_higher_priority_notification_is_not_an_active_trigger_find);
    RUN_TEST(test_an_unchanged_notification_set_does_not_reload);
    RUN_TEST(test_notifications_wait_for_the_splash_including_the_pass_it_finishes);
    RUN_TEST(test_errors_wait_for_the_splash_too);
    RUN_TEST(test_a_short_press_skipping_the_splash_loads_the_target_in_that_pass);
    RUN_TEST(test_a_long_press_on_the_splash_is_ignored);
    RUN_TEST(test_the_splash_ending_by_itself_cancels_the_press_in_progress);
    RUN_TEST(test_a_press_completing_as_the_splash_ends_is_dropped);
    RUN_TEST(test_splash_finished_is_ignored_after_the_splash);
    RUN_TEST(test_lights_during_the_splash_change_the_theme_but_not_the_panel);
    RUN_TEST(test_a_short_press_moves_to_the_next_screen_and_wraps);
    RUN_TEST(test_a_short_press_with_one_screen_does_nothing);
    RUN_TEST(test_a_long_press_on_oil_flashes_no_actions_and_changes_nothing);
    RUN_TEST(test_a_long_press_on_config_activates_it_without_a_reload);
    RUN_TEST(test_presses_on_an_active_screen_go_to_the_panel_with_their_start_time);
    RUN_TEST(test_deactivate_returns_the_screen_to_view_mode_without_a_reload);
    RUN_TEST(test_deactivate_does_nothing_in_view_mode);
    RUN_TEST(test_a_mask_change_applies_to_the_next_short_press_without_a_load);
    RUN_TEST(test_a_notification_over_an_active_screen_deactivates_it);
    RUN_TEST(test_an_error_over_an_active_screen_deactivates_it);
    RUN_TEST(test_the_screen_returns_in_view_mode_when_the_notification_clears);
    RUN_TEST(test_a_screen_in_view_mode_keeps_its_mode_under_a_notification);
    RUN_TEST(test_the_error_panel_loads_once_while_errors_stay);
    RUN_TEST(test_errors_expiring_while_shown_restore_the_screen);
    RUN_TEST(test_a_short_press_removes_the_shown_error_and_restores_the_screen);
    RUN_TEST(test_a_short_press_with_more_errors_shows_the_next_without_a_load);
    RUN_TEST(test_a_short_press_removes_a_critical_error_too);
    RUN_TEST(test_a_long_press_on_the_error_panel_clears_all_and_dismisses_key_and_lock);
    RUN_TEST(test_the_error_over_a_key_notification_restores_it_when_dismissed);
    RUN_TEST(test_a_line_cleared_during_the_error_panel_is_not_restored);
    RUN_TEST(test_a_more_severe_error_replaces_the_shown_one_without_a_load);
    RUN_TEST(test_the_error_theme_applies_every_pass_while_an_error_shows);
    RUN_TEST(test_the_lights_theme_is_restored_when_the_error_is_dismissed);
    RUN_TEST(test_a_short_press_dismisses_the_lock_and_restores_the_screen);
    RUN_TEST(test_a_dismissed_lock_comes_back_after_the_line_goes_off_and_on);
    RUN_TEST(test_a_dismissed_key_comes_back_on_a_key_state_change);
    RUN_TEST(test_a_notification_that_becomes_active_while_another_is_dismissed_shows);
    RUN_TEST(test_a_short_press_on_key_with_a_lock_behind_shows_the_lock);
    RUN_TEST(test_a_long_press_dismisses_every_notification);
    RUN_TEST(test_a_long_press_on_a_lock_dismisses_all);
    RUN_TEST(test_a_long_press_on_an_oil_alarm_dismisses_all_and_a_short_press_one);
    RUN_TEST(test_a_press_in_progress_when_a_notification_shows_is_cancelled);
    RUN_TEST(test_a_press_completing_as_a_notification_shows_does_nothing_on_the_screen);
    RUN_TEST(test_a_long_press_completing_as_a_notification_shows_does_not_activate_the_screen);
    RUN_TEST(test_a_press_completing_as_a_notification_shows_does_not_reach_an_active_screen);
    RUN_TEST(test_a_press_completing_as_a_notification_shows_does_not_dismiss_the_one_below);
    RUN_TEST(test_a_press_completing_as_the_shown_notification_clears_does_not_reach_the_screen);
    RUN_TEST(test_a_long_press_on_a_notification_that_clears_does_not_activate_the_screen_below);
    RUN_TEST(test_a_press_completing_as_the_shown_error_expires_is_dropped);
    RUN_TEST(test_a_press_completing_as_the_shown_error_is_replaced_is_dropped);
    RUN_TEST(test_a_press_completing_on_a_key_state_change_is_dropped);
    RUN_TEST(test_a_dismiss_does_not_cancel_the_next_press);
    RUN_TEST(test_a_screen_change_by_a_press_does_not_cancel_anything);
    RUN_TEST(test_at_most_one_load_per_pass_and_the_notification_wins_over_the_press);
    RUN_TEST(test_events_keep_the_order_they_were_decided_in);
    RUN_TEST(test_the_busiest_pass_fits_in_the_event_buffer);
    RUN_TEST(test_theme_follows_the_lights_line);
    RUN_TEST(test_the_theme_follows_the_lights_while_config_is_active);
    return UNITY_END();
}
