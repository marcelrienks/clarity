#include <unity.h>

#include "clarity/core/navigator.h"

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

void ExpectLoad(PanelId panel, const NavStep &step)
{
    TEST_ASSERT_TRUE(step.load);
    TEST_ASSERT_EQUAL(panel, step.panel);
}

void ExpectNoLoad(const NavStep &step)
{
    TEST_ASSERT_FALSE(step.load);
}

/// A navigator past its splash and on the user panel (Oil), no lines active
Navigator OnOil()
{
    Navigator nav;
    const NavStep s = nav.Begin(kNone, PanelId::Oil, false);
    ExpectLoad(PanelId::Oil, s);
    return nav;
}

/// Past the splash with the lock override shown
Navigator OnLock()
{
    Navigator nav = OnOil();
    ExpectLoad(PanelId::Lock, nav.Step(kLock, false, false));
    return nav;
}

/// Past the splash with the error panel shown
Navigator OnError(const VehicleInputs &vehicle = kNone)
{
    Navigator nav;
    nav.Begin(vehicle, PanelId::Oil, false);
    ExpectLoad(PanelId::Error, nav.Step(vehicle, true, false));
    return nav;
}
} // namespace

// ---- Begin ----

void test_begin_shows_the_user_panel_directly_without_the_splash_setting()
{
    Navigator nav;
    const NavStep s = nav.Begin(kNone, PanelId::Oil, false);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.Current());
    TEST_ASSERT_TRUE(Has(s, NavEventKind::Request));
}

void test_begin_with_splash_loads_the_splash_and_remembers_the_target()
{
    Navigator nav;
    const NavStep s = nav.Begin(kNone, PanelId::Oil, true);
    ExpectLoad(PanelId::Splash, s);
    TEST_ASSERT_EQUAL(PanelId::Splash, nav.Current());
    // The request for the user panel is announced even though the splash is loaded first
    TEST_ASSERT_EQUAL(NavEventKind::Request, s.events[IndexOf(s, NavEventKind::Request)].kind);
    TEST_ASSERT_EQUAL(PanelId::Oil, s.events[IndexOf(s, NavEventKind::Request)].panel);

    // Splash still running: nothing happens
    ExpectNoLoad(nav.Step(kNone, false, false));
    // Splash done: the target loads
    ExpectLoad(PanelId::Oil, nav.Step(kNone, false, true));
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.Current());
}

void test_begin_honours_the_user_panel_setting()
{
    Navigator nav;
    ExpectLoad(PanelId::Config, nav.Begin(kNone, PanelId::Config, false));
}

void test_boot_with_key_present_skips_the_splash_and_the_user_panel()
{
    Navigator nav;
    const NavStep s = nav.Begin(kKeyPresent, PanelId::Oil, true);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyPresentActivate));
    TEST_ASSERT_EQUAL(PanelId::Key, nav.Current());
    // The override is already applied: the next pass does nothing
    ExpectNoLoad(nav.Step(kKeyPresent, false, false));
}

void test_boot_with_lock_skips_the_splash()
{
    Navigator nav;
    ExpectLoad(PanelId::Lock, nav.Begin(kLock, PanelId::Oil, true));
}

void test_boot_with_key_not_present_shows_the_red_key_panel()
{
    Navigator nav;
    const NavStep s = nav.Begin(kKeyNotPresent, PanelId::Oil, true);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_boot_with_lights_on_applies_night_before_the_first_panel()
{
    Navigator nav;
    const NavStep s = nav.Begin(kLights, PanelId::Oil, false);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    const int theme = IndexOf(s, NavEventKind::ApplyTheme);
    TEST_ASSERT_TRUE(theme >= 0);
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[theme].theme);
    TEST_ASSERT_TRUE(theme < IndexOf(s, NavEventKind::Request));
}

// ---- Override priority ----

void test_key_present_wins_over_key_not_present_and_lock()
{
    Navigator nav = OnOil();
    const NavStep s = nav.Step(VehicleInputs{true, true, true, false}, false, false);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
}

void test_key_not_present_wins_over_lock()
{
    Navigator nav = OnOil();
    const NavStep s = nav.Step(VehicleInputs{false, true, true, false}, false, false);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_lock_loads_the_lock_panel()
{
    Navigator nav = OnOil();
    const NavStep s = nav.Step(kLock, false, false);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockEngagedActivate));
    TEST_ASSERT_EQUAL(PanelId::Lock, nav.Current());
}

void test_nothing_changes_nothing_loads()
{
    Navigator nav = OnOil();
    for (int i = 0; i < 3; ++i)
    {
        const NavStep s = nav.Step(kNone, false, false);
        ExpectNoLoad(s);
        TEST_ASSERT_FALSE(Has(s, NavEventKind::Request));
    }
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.Current());
}

void test_a_lower_priority_line_changing_under_a_higher_one_does_nothing()
{
    Navigator nav = OnOil();
    ExpectLoad(PanelId::Key, nav.Step(kKeyPresent, false, false));
    // Lock engages while the key is present: the key panel stays
    ExpectNoLoad(nav.Step(VehicleInputs{true, false, true, false}, false, false));
}

// ---- Key state change, re-activation, restoration ----

void test_key_state_change_reloads_the_key_panel_with_the_new_state()
{
    Navigator nav = OnOil();
    ExpectLoad(PanelId::Key, nav.Step(kKeyPresent, false, false));
    const NavStep s = nav.Step(kKeyNotPresent, false, false);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

void test_last_override_clearing_restores_the_user_panel()
{
    Navigator nav = OnLock();
    const NavStep s = nav.Step(kNone, false, false);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockDisengagedDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.Current());
}

void test_clearing_the_key_while_the_lock_holds_shows_the_lock_panel()
{
    Navigator nav = OnOil();
    ExpectLoad(PanelId::Key, nav.Step(VehicleInputs{true, false, true, false}, false, false));
    const NavStep s = nav.Step(kLock, false, false);
    ExpectLoad(PanelId::Lock, s);
    // The deactivation is only noted when no override is left (restoration)
    TEST_ASSERT_FALSE(Has(s, NavEventKind::KeyPresentDeactivate));
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LockEngagedActivate));
}

void test_a_remaining_override_is_reactivated_when_another_clears()
{
    Navigator nav = OnOil();
    // Key present is shown, lock also held. The lock line clears: the request is unchanged, but the key panel
    // is reloaded
    ExpectLoad(PanelId::Key, nav.Step(VehicleInputs{true, false, true, false}, false, false));
    const NavStep s = nav.Step(kKeyPresent, false, false);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::KeyPresentActivate));
    // And only once
    ExpectNoLoad(nav.Step(kKeyPresent, false, false));
}

void test_an_unchanged_override_set_does_not_reload()
{
    Navigator nav = OnOil();
    ExpectLoad(PanelId::Key, nav.Step(VehicleInputs{true, false, true, false}, false, false));
    ExpectNoLoad(nav.Step(VehicleInputs{true, false, true, false}, false, false));
}

// ---- Splash ----

void test_overrides_wait_for_the_splash_including_the_pass_it_finishes()
{
    Navigator nav;
    nav.Begin(kNone, PanelId::Oil, true);
    // Lock engages during the splash: deferred
    ExpectNoLoad(nav.Step(kLock, false, false));
    ExpectNoLoad(nav.Step(kLock, false, false));
    // The splash finishes: its target loads, not the lock panel
    ExpectLoad(PanelId::Oil, nav.Step(kLock, false, true));
    // The next pass acts on the lock line
    ExpectLoad(PanelId::Lock, nav.Step(kLock, false, false));
}

void test_errors_wait_for_the_splash_too()
{
    Navigator nav;
    nav.Begin(kNone, PanelId::Oil, true);
    ExpectNoLoad(nav.Step(kNone, true, false));
    ExpectLoad(PanelId::Oil, nav.Step(kNone, true, true));
    ExpectLoad(PanelId::Error, nav.Step(kNone, true, false));
}

void test_a_short_press_skipping_the_splash_just_reports_it_finished()
{
    Navigator nav;
    nav.Begin(kNone, PanelId::Oil, true);
    // Q-08: the splash reports finished early; the target loads in that very pass
    const NavStep s = nav.Step(kNone, false, true);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.Current());
}

void test_splash_finished_is_ignored_after_the_splash()
{
    Navigator nav = OnOil();
    ExpectNoLoad(nav.Step(kNone, false, true));
}

void test_lights_during_the_splash_change_the_theme_but_not_the_panel()
{
    Navigator nav;
    nav.Begin(kNone, PanelId::Oil, true);
    const NavStep s = nav.Step(kLights, false, false);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[IndexOf(s, NavEventKind::ApplyTheme)].theme);
}

// ---- Config ----

void test_config_opens_over_the_user_panel_and_exit_returns_to_it()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    ExpectLoad(PanelId::Config, nav.Step(kNone, false, false));
    TEST_ASSERT_EQUAL(PanelId::Config, nav.Current());
    TEST_ASSERT_EQUAL(PanelId::Oil, nav.UserPanel());
    nav.OnIntent(NavIntent::ExitConfig);
    ExpectLoad(PanelId::Oil, nav.Step(kNone, false, false));
}

void test_restoration_from_an_override_over_config_returns_to_the_user_panel()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    nav.Step(kNone, false, false);
    ExpectLoad(PanelId::Lock, nav.Step(kLock, false, false));
    const NavStep s = nav.Step(kNone, false, false);
    ExpectLoad(PanelId::Oil, s); // the user panel, not Config
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
}

void test_a_non_default_user_panel_is_the_restoration_target()
{
    Navigator nav;
    nav.Begin(kNone, PanelId::Config, false);
    ExpectLoad(PanelId::Lock, nav.Step(kLock, false, false));
    ExpectLoad(PanelId::Config, nav.Step(kNone, false, false));
}

void test_a_later_intent_replaces_an_earlier_one_and_none_does_not_clear_it()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    nav.OnIntent(NavIntent::None);
    ExpectLoad(PanelId::Config, nav.Step(kNone, false, false));
    nav.OnIntent(NavIntent::ExitConfig);
    nav.OnIntent(NavIntent::OpenConfig);
    ExpectLoad(PanelId::Config, nav.Step(kNone, false, false));
}

void test_an_intent_is_consumed_by_one_step()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    nav.Step(kNone, false, false);
    ExpectNoLoad(nav.Step(kNone, false, false));
}

// ---- Error panel ----

void test_errors_load_the_error_panel_over_any_override()
{
    Navigator nav = OnLock();
    const NavStep s = nav.Step(kLock, true, false);
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ErrorOccurred));
}

void test_the_error_panel_loads_once_while_errors_stay()
{
    Navigator nav = OnError();
    ExpectNoLoad(nav.Step(kNone, true, false));
    ExpectNoLoad(nav.Step(kNone, true, false));
}

void test_clearing_the_errors_restores_the_user_panel()
{
    Navigator nav = OnError();
    nav.OnIntent(NavIntent::ClearErrors);
    const NavStep s = nav.Step(kNone, false, false);
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
}

void test_errors_expiring_while_the_error_panel_is_shown_restore_the_user_panel()
{
    Navigator nav = OnError();
    const NavStep s = nav.Step(kNone, false, false); // no intent: the log emptied by expiry
    ExpectLoad(PanelId::Oil, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::RestoringToUserPanel));
}

void test_key_and_lock_changes_during_the_error_panel_are_acted_on_when_it_is_left()
{
    Navigator nav = OnError();
    // Lock engages and the key arrives while the error panel is shown: nothing loads
    ExpectNoLoad(nav.Step(kLock, true, false));
    ExpectNoLoad(nav.Step(VehicleInputs{true, false, true, false}, true, false));
    // The errors are cleared: the override that is active now is shown, not the user panel
    nav.OnIntent(NavIntent::ClearErrors);
    const NavStep s = nav.Step(VehicleInputs{true, false, true, false}, false, false);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::Present, s.key);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ActiveTriggerFound));
}

void test_restoration_to_a_still_active_override_when_an_override_was_behind_the_error()
{
    Navigator nav = OnLock();
    ExpectLoad(PanelId::Error, nav.Step(kLock, true, false));
    nav.OnIntent(NavIntent::ClearErrors);
    const NavStep s = nav.Step(kLock, false, false);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::ActiveTriggerFound));
    ExpectNoLoad(nav.Step(kLock, false, false));
}

void test_an_override_that_cleared_during_the_error_panel_is_not_restored()
{
    Navigator nav = OnLock();
    nav.Step(kLock, true, false); // Error shown
    nav.Step(kNone, true, false); // lock clears behind it
    nav.OnIntent(NavIntent::ClearErrors);
    ExpectLoad(PanelId::Oil, nav.Step(kNone, false, false));
}

void test_the_lights_theme_is_restored_when_the_error_panel_is_left()
{
    Navigator nav = OnError();
    nav.Step(kLights, true, false); // lights on behind the error panel: theme not touched while it shows
    nav.OnIntent(NavIntent::ClearErrors);
    const NavStep s = nav.Step(kLights, false, false);
    ExpectLoad(PanelId::Oil, s);
    // The step ends with the Night theme set before the panel loads
    const int theme = IndexOf(s, NavEventKind::ApplyTheme);
    TEST_ASSERT_TRUE(theme >= 0);
    int last = -1;
    for (size_t i = 0; i < s.count; ++i)
    {
        if (s.events[i].kind == NavEventKind::ApplyTheme)
        {
            last = static_cast<int>(i);
        }
    }
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[last].theme);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
}

void test_the_error_panel_does_not_act_on_lines_while_shown()
{
    Navigator nav = OnError();
    const NavStep s = nav.Step(kKeyPresent, true, false);
    ExpectNoLoad(s);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::KeyPresentActivate));
    TEST_ASSERT_FALSE(Has(s, NavEventKind::ApplyTheme)); // the Error theme stays
}

// ---- One transition per pass ----

void test_at_most_one_load_per_pass_and_later_requests_win()
{
    // Intent and a line change in the same pass: the line's override replaces the intent's request
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    const NavStep s = nav.Step(kLock, false, false);
    ExpectLoad(PanelId::Lock, s);
    TEST_ASSERT_EQUAL(2, CountOf(s, NavEventKind::Request)); // Config was requested, then replaced
    TEST_ASSERT_EQUAL(PanelId::Lock, nav.Current());
}

void test_errors_win_over_an_intent_and_a_line_in_the_same_pass()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    const NavStep s = nav.Step(kLock, true, false);
    ExpectLoad(PanelId::Error, s);
    TEST_ASSERT_EQUAL(3, CountOf(s, NavEventKind::Request));
}

void test_events_keep_the_order_they_were_decided_in()
{
    Navigator nav = OnOil();
    nav.OnIntent(NavIntent::OpenConfig);
    const NavStep s = nav.Step(VehicleInputs{false, false, true, true}, true, false);
    // intent request, then the lights and theme, then the lock override, then the error
    const int intent = IndexOf(s, NavEventKind::Request);
    const int lights = IndexOf(s, NavEventKind::LightsOn);
    const int theme = IndexOf(s, NavEventKind::ApplyTheme);
    const int lock = IndexOf(s, NavEventKind::LockEngagedActivate);
    const int error = IndexOf(s, NavEventKind::ErrorOccurred);
    TEST_ASSERT_TRUE(intent < lights);
    TEST_ASSERT_TRUE(lights < theme);
    TEST_ASSERT_TRUE(theme < lock);
    TEST_ASSERT_TRUE(lock < error);
}

void test_the_busiest_pass_fits_in_the_event_buffer()
{
    // Error panel shown, key present and lock held behind it, then everything changes at once with the errors
    // cleared: restoration plus deactivation events
    Navigator nav = OnError(VehicleInputs{true, false, true, false});
    nav.OnIntent(NavIntent::ClearErrors);
    const NavStep s = nav.Step(VehicleInputs{false, true, false, true}, false, false);
    TEST_ASSERT_TRUE(s.count < NavStep::MAX_EVENTS);
    ExpectLoad(PanelId::Key, s);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, s.key);
}

// ---- Theme ----

void test_theme_follows_the_lights_line()
{
    Navigator nav = OnOil();
    NavStep s = nav.Step(kLights, false, false);
    ExpectNoLoad(s);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOn));
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[IndexOf(s, NavEventKind::ApplyTheme)].theme);

    s = nav.Step(kLights, false, false);
    TEST_ASSERT_FALSE(Has(s, NavEventKind::LightsOn)); // the change is announced once
    TEST_ASSERT_EQUAL(ThemeId::Night, s.events[IndexOf(s, NavEventKind::ApplyTheme)].theme);

    s = nav.Step(kNone, false, false);
    TEST_ASSERT_TRUE(Has(s, NavEventKind::LightsOff));
    TEST_ASSERT_EQUAL(ThemeId::Day, s.events[IndexOf(s, NavEventKind::ApplyTheme)].theme);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_begin_shows_the_user_panel_directly_without_the_splash_setting);
    RUN_TEST(test_begin_with_splash_loads_the_splash_and_remembers_the_target);
    RUN_TEST(test_begin_honours_the_user_panel_setting);
    RUN_TEST(test_boot_with_key_present_skips_the_splash_and_the_user_panel);
    RUN_TEST(test_boot_with_lock_skips_the_splash);
    RUN_TEST(test_boot_with_key_not_present_shows_the_red_key_panel);
    RUN_TEST(test_boot_with_lights_on_applies_night_before_the_first_panel);
    RUN_TEST(test_key_present_wins_over_key_not_present_and_lock);
    RUN_TEST(test_key_not_present_wins_over_lock);
    RUN_TEST(test_lock_loads_the_lock_panel);
    RUN_TEST(test_nothing_changes_nothing_loads);
    RUN_TEST(test_a_lower_priority_line_changing_under_a_higher_one_does_nothing);
    RUN_TEST(test_key_state_change_reloads_the_key_panel_with_the_new_state);
    RUN_TEST(test_last_override_clearing_restores_the_user_panel);
    RUN_TEST(test_clearing_the_key_while_the_lock_holds_shows_the_lock_panel);
    RUN_TEST(test_a_remaining_override_is_reactivated_when_another_clears);
    RUN_TEST(test_an_unchanged_override_set_does_not_reload);
    RUN_TEST(test_overrides_wait_for_the_splash_including_the_pass_it_finishes);
    RUN_TEST(test_errors_wait_for_the_splash_too);
    RUN_TEST(test_a_short_press_skipping_the_splash_just_reports_it_finished);
    RUN_TEST(test_splash_finished_is_ignored_after_the_splash);
    RUN_TEST(test_lights_during_the_splash_change_the_theme_but_not_the_panel);
    RUN_TEST(test_config_opens_over_the_user_panel_and_exit_returns_to_it);
    RUN_TEST(test_restoration_from_an_override_over_config_returns_to_the_user_panel);
    RUN_TEST(test_a_non_default_user_panel_is_the_restoration_target);
    RUN_TEST(test_a_later_intent_replaces_an_earlier_one_and_none_does_not_clear_it);
    RUN_TEST(test_an_intent_is_consumed_by_one_step);
    RUN_TEST(test_errors_load_the_error_panel_over_any_override);
    RUN_TEST(test_the_error_panel_loads_once_while_errors_stay);
    RUN_TEST(test_clearing_the_errors_restores_the_user_panel);
    RUN_TEST(test_errors_expiring_while_the_error_panel_is_shown_restore_the_user_panel);
    RUN_TEST(test_key_and_lock_changes_during_the_error_panel_are_acted_on_when_it_is_left);
    RUN_TEST(test_restoration_to_a_still_active_override_when_an_override_was_behind_the_error);
    RUN_TEST(test_an_override_that_cleared_during_the_error_panel_is_not_restored);
    RUN_TEST(test_the_lights_theme_is_restored_when_the_error_panel_is_left);
    RUN_TEST(test_the_error_panel_does_not_act_on_lines_while_shown);
    RUN_TEST(test_at_most_one_load_per_pass_and_later_requests_win);
    RUN_TEST(test_errors_win_over_an_intent_and_a_line_in_the_same_pass);
    RUN_TEST(test_events_keep_the_order_they_were_decided_in);
    RUN_TEST(test_the_busiest_pass_fits_in_the_event_buffer);
    RUN_TEST(test_theme_follows_the_lights_line);
    return UNITY_END();
}
