#include <unity.h>

#include "clarity/core/notification.h"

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

Conditions Cond(VehicleInputs vehicle = kNone, bool pressure = false, bool temperature = false)
{
    Conditions c;
    c.vehicle = vehicle;
    c.oil_pressure_low = pressure;
    c.oil_temperature_high = temperature;
    return c;
}

uint32_t Report(ErrorLog &log, ErrorLevel level, const char *source)
{
    log.Report(0, level, Fault::DebugTest, source);
    return log.At(log.Count() - 1).serial;
}

Shown Pass(Notifications &n, const ErrorLog &log, const Conditions &c)
{
    n.Update(c);
    return n.Top(log);
}
} // namespace

void test_nothing_shows_when_nothing_is_active()
{
    Notifications n;
    ErrorLog log;
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond()).source);
}

void test_priority_order_pressure_temperature_error_key_lock()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Warning, "w");
    const VehicleInputs all{true, false, true, false};

    TEST_ASSERT_EQUAL(Source::OilPressure, Pass(n, log, Cond(all, true, true)).source);
    n.Dismiss(Source::OilPressure);
    TEST_ASSERT_EQUAL(Source::OilTemperature, Pass(n, log, Cond(all, true, true)).source);
    n.Dismiss(Source::OilTemperature);
    TEST_ASSERT_EQUAL(Source::Error, Pass(n, log, Cond(all, true, true)).source);
    log.Clear();
    TEST_ASSERT_EQUAL(Source::Key, Pass(n, log, Cond(all, true, true)).source);
    n.Dismiss(Source::Key);
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(all, true, true)).source);
    n.Dismiss(Source::Lock);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond(all, true, true)).source);
}

void test_errors_show_most_severe_then_oldest_with_the_entry_serial()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Warning, "w");
    const uint32_t e1 = Report(log, ErrorLevel::Error, "e1");
    Report(log, ErrorLevel::Error, "e2");
    Shown shown = Pass(n, log, Cond());
    TEST_ASSERT_EQUAL(Source::Error, shown.source);
    TEST_ASSERT_EQUAL_UINT32(e1, shown.error_serial);

    const uint32_t c = Report(log, ErrorLevel::Critical, "c");
    shown = Pass(n, log, Cond());
    TEST_ASSERT_EQUAL_UINT32(c, shown.error_serial);
}

void test_two_errors_are_two_identities()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Error, "a");
    Report(log, ErrorLevel::Error, "b");
    const Shown first = Pass(n, log, Cond());
    n.Dismiss(first, log);
    const Shown second = Pass(n, log, Cond());
    TEST_ASSERT_EQUAL(Source::Error, second.source);
    TEST_ASSERT_TRUE(first != second);
    TEST_ASSERT_TRUE(second == Pass(n, log, Cond()));
}

void test_a_dismissed_held_source_stays_hidden_until_the_condition_clears_and_returns()
{
    Notifications n;
    ErrorLog log;
    TEST_ASSERT_EQUAL(Source::OilPressure, Pass(n, log, Cond(kNone, true)).source);
    n.Dismiss(Source::OilPressure);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond(kNone, true)).source);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond(kNone, true)).source);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond(kNone, false)).source);
    TEST_ASSERT_EQUAL(Source::OilPressure, Pass(n, log, Cond(kNone, true)).source);
}

void test_top_held_ignores_errors()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Error, "a");
    n.Update(Cond(kLock));
    TEST_ASSERT_TRUE(n.Top(log).source == Source::Error);
    TEST_ASSERT_TRUE(n.TopHeld().source == Source::Lock);
    n.Update(Cond());
    TEST_ASSERT_TRUE(n.TopHeld().source == Source::None);
}

void test_a_source_that_clears_while_not_dismissed_stops_showing()
{
    Notifications n;
    ErrorLog log;
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(kLock)).source);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond()).source);
}

void test_key_state_change_re_arms_a_dismissed_key()
{
    Notifications n;
    ErrorLog log;
    Shown shown = Pass(n, log, Cond(kKeyNotPresent));
    TEST_ASSERT_EQUAL(KeyState::NotPresent, shown.key);
    n.Dismiss(Source::Key);
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond(kKeyNotPresent)).source);
    shown = Pass(n, log, Cond(kKeyPresent));
    TEST_ASSERT_EQUAL(Source::Key, shown.source);
    TEST_ASSERT_EQUAL(KeyState::Present, shown.key);
}

void test_key_present_wins_over_not_present()
{
    Notifications n;
    ErrorLog log;
    const VehicleInputs both{true, true, false, false};
    TEST_ASSERT_EQUAL(KeyState::Present, Pass(n, log, Cond(both)).key);
}

void test_another_source_still_shows_while_one_is_dismissed()
{
    Notifications n;
    ErrorLog log;
    TEST_ASSERT_EQUAL(Source::OilPressure, Pass(n, log, Cond(kLock, true)).source);
    n.Dismiss(Source::OilPressure);
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(kLock, true)).source);
    // A source that becomes active later shows too
    TEST_ASSERT_EQUAL(Source::OilTemperature, Pass(n, log, Cond(kLock, true, true)).source);
}

void test_dismiss_of_an_inactive_source_is_ignored()
{
    Notifications n;
    ErrorLog log;
    n.Dismiss(Source::Lock); // not active: must not pre-dismiss the next lock
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(kLock)).source);
    n.Dismiss(Source::Error);
    n.Dismiss(Source::None);
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(kLock)).source);
}

void test_dismissing_an_error_removes_it_from_the_log_at_any_level()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Critical, "c");
    const Shown shown = Pass(n, log, Cond());
    n.Dismiss(shown, log);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond()).source);
}

void test_dismiss_all_clears_errors_and_dismisses_held()
{
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Critical, "c");
    Report(log, ErrorLevel::Warning, "w");
    const Conditions c = Cond(VehicleInputs{true, false, true, false}, true, true);
    n.Update(c);
    n.DismissAll(log);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, c).source);
    // They return once their conditions clear and come back
    TEST_ASSERT_EQUAL(Source::None, Pass(n, log, Cond()).source);
    TEST_ASSERT_EQUAL(Source::OilPressure, Pass(n, log, c).source);
}

void test_dismiss_all_does_not_pre_dismiss_inactive_sources()
{
    Notifications n;
    ErrorLog log;
    n.Update(Cond());
    n.DismissAllHeld();
    TEST_ASSERT_EQUAL(Source::Lock, Pass(n, log, Cond(kLock)).source);
}

void test_theme_per_source()
{
    TEST_ASSERT_EQUAL(ThemeId::Error, ThemeFor(Source::OilPressure, false));
    TEST_ASSERT_EQUAL(ThemeId::Error, ThemeFor(Source::OilTemperature, true));
    TEST_ASSERT_EQUAL(ThemeId::Error, ThemeFor(Source::Error, true));
    TEST_ASSERT_EQUAL(ThemeId::Night, ThemeFor(Source::Key, true));
    TEST_ASSERT_EQUAL(ThemeId::Day, ThemeFor(Source::Lock, false));
    TEST_ASSERT_EQUAL(ThemeId::Night, ThemeFor(Source::None, true));
    TEST_ASSERT_EQUAL(ThemeId::Day, ThemeFor(Source::None, false));
}

void test_every_source_shows_whatever_screen_is_active()
{
    // Q-53: the notifications take no screen as input, so none is held back by one
    for (const Conditions &c : {Cond(kNone, true), Cond(kNone, false, true), Cond(kKeyPresent), Cond(kLock)})
    {
        Notifications n;
        ErrorLog log;
        TEST_ASSERT_NOT_EQUAL(Source::None, Pass(n, log, c).source);
    }
    Notifications n;
    ErrorLog log;
    Report(log, ErrorLevel::Warning, "w");
    TEST_ASSERT_EQUAL(Source::Error, Pass(n, log, Cond()).source);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_nothing_shows_when_nothing_is_active);
    RUN_TEST(test_priority_order_pressure_temperature_error_key_lock);
    RUN_TEST(test_errors_show_most_severe_then_oldest_with_the_entry_serial);
    RUN_TEST(test_two_errors_are_two_identities);
    RUN_TEST(test_a_dismissed_held_source_stays_hidden_until_the_condition_clears_and_returns);
    RUN_TEST(test_top_held_ignores_errors);
    RUN_TEST(test_a_source_that_clears_while_not_dismissed_stops_showing);
    RUN_TEST(test_key_state_change_re_arms_a_dismissed_key);
    RUN_TEST(test_key_present_wins_over_not_present);
    RUN_TEST(test_another_source_still_shows_while_one_is_dismissed);
    RUN_TEST(test_dismiss_of_an_inactive_source_is_ignored);
    RUN_TEST(test_dismissing_an_error_removes_it_from_the_log_at_any_level);
    RUN_TEST(test_dismiss_all_clears_errors_and_dismisses_held);
    RUN_TEST(test_dismiss_all_does_not_pre_dismiss_inactive_sources);
    RUN_TEST(test_theme_per_source);
    RUN_TEST(test_every_source_shows_whatever_screen_is_active);
    return UNITY_END();
}
