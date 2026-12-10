#include <cstdint>

#include <unity.h>

#include "clarity/core/input_sampler.h"

using clarity::core::ButtonEvent;
using clarity::core::InputSampler;
using clarity::core::KeyState;
using clarity::core::OverridePanel;
using clarity::core::RawInputs;
using clarity::core::VehicleInputs;

void setUp()
{
}
void tearDown()
{
}

namespace
{
constexpr uint32_t VEHICLE_MS = InputSampler::VEHICLE_DEBOUNCE_MS;
constexpr uint32_t BUTTON_MS = InputSampler::BUTTON_DEBOUNCE_MS;
constexpr uint32_t HOLD_MS = InputSampler::LINE_OFF_HOLD_MS;

RawInputs With(bool kp, bool knp, bool lock, bool lights, bool button = false, bool debug = false)
{
    RawInputs r;
    r.key_present = kp;
    r.key_not_present = knp;
    r.lock = lock;
    r.lights = lights;
    r.button = button;
    r.debug_error = debug;
    return r;
}

void AssertVehicle(bool kp, bool knp, bool lock, bool lights, const VehicleInputs &v)
{
    TEST_ASSERT_EQUAL(kp, v.key_present);
    TEST_ASSERT_EQUAL(knp, v.key_not_present);
    TEST_ASSERT_EQUAL(lock, v.lock);
    TEST_ASSERT_EQUAL(lights, v.lights);
}
} // namespace

void test_all_inactive_by_default()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    AssertVehicle(false, false, false, false, s.Vehicle());
    TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    TEST_ASSERT_FALSE(s.DebugErrorEdge());
}

void test_lines_active_at_boot_are_seen_at_once()
{
    InputSampler s;
    s.Begin(0, With(false, false, true, false));
    AssertVehicle(false, false, true, false, s.Vehicle());

    InputSampler k;
    k.Begin(0, With(true, false, false, true));
    AssertVehicle(true, false, false, true, k.Vehicle());
}

void test_vehicle_change_needs_the_debounce_period()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    s.Sample(10, With(false, false, true, false));
    AssertVehicle(false, false, false, false, s.Vehicle());
    s.Sample(10 + VEHICLE_MS - 1, With(false, false, true, false));
    AssertVehicle(false, false, false, false, s.Vehicle());
    s.Sample(10 + VEHICLE_MS, With(false, false, true, false));
    AssertVehicle(false, false, true, false, s.Vehicle());
}

void test_vehicle_bounce_is_ignored()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    uint32_t t = 0;
    for (int i = 0; i < 20; ++i)
    {
        t += 10;
        s.Sample(t, With(false, false, false, (i % 2) == 0));
        AssertVehicle(false, false, false, false, s.Vehicle());
    }
}

void test_lines_are_independent()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    s.Sample(5, With(false, true, false, false));
    s.Sample(5 + VEHICLE_MS, With(false, true, false, true));
    AssertVehicle(false, true, false, false, s.Vehicle());
    s.Sample(5 + 2 * VEHICLE_MS, With(false, true, false, true));
    AssertVehicle(false, true, false, true, s.Vehicle());
}

void test_short_press_through_the_debounce()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    uint32_t t = 100;
    // Held 300 ms raw; the debounced press starts BUTTON_MS later
    for (; t <= 400; t += 10)
    {
        s.Sample(t, With(false, false, false, false, true));
        TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    }
    ButtonEvent seen = ButtonEvent::None;
    for (; t <= 600; t += 10)
    {
        s.Sample(t, RawInputs{});
        if (s.Button() != ButtonEvent::None)
        {
            seen = s.Button();
        }
    }
    TEST_ASSERT_EQUAL(ButtonEvent::Short, seen);
}

void test_press_shorter_than_debounce_gives_nothing()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    s.Sample(100, With(false, false, false, false, true));
    for (uint32_t t = 110; t < 100 + BUTTON_MS - 10; t += 10)
    {
        s.Sample(t, RawInputs{});
        TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    }
    for (uint32_t t = 100 + BUTTON_MS; t < 2000; t += 10)
    {
        s.Sample(t, RawInputs{});
        TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    }
}

void test_long_press_fires_once_while_held()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    int longs = 0;
    int others = 0;
    for (uint32_t t = 100; t < 4000; t += 10)
    {
        s.Sample(t, With(false, false, false, false, true));
        longs += s.Button() == ButtonEvent::Long;
        others += s.Button() == ButtonEvent::Short;
    }
    TEST_ASSERT_EQUAL(1, longs);
    TEST_ASSERT_EQUAL(0, others);
    for (uint32_t t = 4000; t < 4400; t += 10)
    {
        s.Sample(t, RawInputs{});
        TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    }
}

void test_button_thresholds_can_change()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    s.SetButtonThresholds(50, 500);
    int longs = 0;
    for (uint32_t t = 100; t < 1000; t += 10)
    {
        s.Sample(t, With(false, false, false, false, true));
        longs += s.Button() == ButtonEvent::Long;
    }
    TEST_ASSERT_EQUAL(1, longs);
}

void test_button_held_at_boot_is_a_press_not_an_event()
{
    InputSampler s;
    s.Begin(0, With(false, false, false, false, true));
    s.Sample(10, With(false, false, false, false, true));
    TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
}

void test_debug_edge_needs_three_stable_samples()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    s.Sample(10, With(false, false, false, false, false, true));
    TEST_ASSERT_FALSE(s.DebugErrorEdge());
    s.Sample(20, With(false, false, false, false, false, true));
    TEST_ASSERT_FALSE(s.DebugErrorEdge());
    s.Sample(30, With(false, false, false, false, false, true));
    TEST_ASSERT_TRUE(s.DebugErrorEdge());
    s.Sample(40, With(false, false, false, false, false, true));
    TEST_ASSERT_FALSE(s.DebugErrorEdge());
}

void test_debug_floating_line_gives_no_edge()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    for (uint32_t t = 10; t < 2000; t += 10)
    {
        // High for two samples, low for one: never three in a row
        s.Sample(t, With(false, false, false, false, false, (t / 10) % 3 != 0));
        TEST_ASSERT_FALSE(s.DebugErrorEdge());
    }
}

void test_debug_high_at_boot_is_not_an_edge_until_released()
{
    InputSampler s;
    s.Begin(0, With(false, false, false, false, false, true));
    for (uint32_t t = 10; t < 100; t += 10)
    {
        s.Sample(t, With(false, false, false, false, false, true));
        TEST_ASSERT_FALSE(s.DebugErrorEdge());
    }
    s.Sample(100, RawInputs{});
    int edges = 0;
    for (uint32_t t = 110; t < 150; t += 10)
    {
        s.Sample(t, With(false, false, false, false, false, true));
        edges += s.DebugErrorEdge();
    }
    TEST_ASSERT_EQUAL(1, edges);
}

void test_debug_each_new_press_is_one_edge()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    int edges = 0;
    uint32_t t = 0;
    for (int press = 0; press < 3; ++press)
    {
        for (int i = 0; i < 6; ++i)
        {
            t += 10;
            s.Sample(t, With(false, false, false, false, false, true));
            edges += s.DebugErrorEdge();
        }
        t += 10;
        s.Sample(t, RawInputs{});
    }
    TEST_ASSERT_EQUAL(3, edges);
}

void test_vehicle_debounce_across_the_millis_wrap()
{
    InputSampler s;
    const uint32_t start = 0xFFFFFFF0u;
    s.Begin(start, RawInputs{});
    s.Sample(start + 5, With(false, false, true, false));
    s.Sample(start + 5 + VEHICLE_MS, With(false, false, true, false));
    AssertVehicle(false, false, true, false, s.Vehicle());
}

void test_button_debounce_period_is_settable()
{
    InputSampler s;
    s.SetButtonDebounce(100);
    s.Begin(0, With(false, false, false, false, false));
    // A press that lasts 90 ms is below the 100 ms contact debounce: no press is ever accepted
    s.Sample(10, With(false, false, false, false, true));
    s.Sample(99, With(false, false, false, false, true));
    s.Sample(100, With(false, false, false, false, false));
    s.Sample(300, With(false, false, false, false, false));
    TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    // Held for 100 ms: accepted, and a long press follows while it stays down
    s.Sample(400, With(false, false, false, false, true));
    s.Sample(500, With(false, false, false, false, true));
    s.Sample(2100, With(false, false, false, false, true));
    TEST_ASSERT_EQUAL(ButtonEvent::Long, s.Button());
}

void test_button_debounce_does_not_touch_vehicle_lines()
{
    InputSampler s;
    s.SetButtonDebounce(100);
    s.Begin(0, With(false, false, false, false));
    s.Sample(10, With(true, false, false, false));
    s.Sample(10 + VEHICLE_MS, With(true, false, false, false));
    AssertVehicle(true, false, false, false, s.Vehicle());
}

void test_cancel_press_drops_the_press_in_progress()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    TEST_ASSERT_FALSE(s.CancelPress());
    uint32_t t = 100;
    for (; t <= 400; t += 10)
    {
        s.Sample(t, With(false, false, false, false, true));
    }
    TEST_ASSERT_TRUE(s.CancelPress());
    for (; t <= 3000; t += 10)
    {
        s.Sample(t, t < 2500 ? With(false, false, false, false, true) : RawInputs{});
        TEST_ASSERT_EQUAL(ButtonEvent::None, s.Button());
    }
}

void test_press_start_is_the_debounced_press_down_time()
{
    InputSampler s;
    s.Begin(0, RawInputs{});
    uint32_t t = 100;
    for (; t <= 400; t += 10)
    {
        s.Sample(t, With(false, false, false, false, true));
    }
    ButtonEvent seen = ButtonEvent::None;
    for (; t <= 600 && seen == ButtonEvent::None; t += 10)
    {
        s.Sample(t, RawInputs{});
        seen = s.Button();
    }
    TEST_ASSERT_EQUAL(ButtonEvent::Short, seen);
    // Raw press at 100; the debounced level goes down once it has been stable for BUTTON_MS
    TEST_ASSERT_EQUAL_UINT32(100 + BUTTON_MS, s.PressStart());
}

// Q-50: a blinking lamp, 0.5 s on and 0.5 s off, reads as one steady on for key present, key not present and lock
void test_blinking_held_line_reads_steady_on()
{
    for (int line = 0; line < 3; ++line)
    {
        InputSampler s;
        s.Begin(0, RawInputs{});
        bool seen_on = false;
        for (uint32_t t = 10; t < 10000; t += 10)
        {
            const bool on = ((t / 500) % 2) == 1;
            s.Sample(t, With(line == 0 && on, line == 1 && on, line == 2 && on, false));
            const VehicleInputs v = s.Vehicle();
            const bool held = line == 0 ? v.key_present : (line == 1 ? v.key_not_present : v.lock);
            if (seen_on)
            {
                TEST_ASSERT_TRUE(held);
            }
            seen_on = seen_on || held;
        }
        TEST_ASSERT_TRUE(seen_on);
    }
}

// The held line clears once it has been debounced off for the hold: the raw drop plus the debounce plus the hold
void test_held_line_clears_after_off_for_the_hold()
{
    InputSampler s;
    s.Begin(0, With(false, false, true, false));
    AssertVehicle(false, false, true, false, s.Vehicle());
    const uint32_t drop = 100;
    const uint32_t off_at = drop + VEHICLE_MS; // the debounced line goes off here
    for (uint32_t t = drop; t < off_at + HOLD_MS; t += 10)
    {
        s.Sample(t, RawInputs{});
        AssertVehicle(false, false, true, false, s.Vehicle());
    }
    s.Sample(off_at + HOLD_MS, RawInputs{});
    AssertVehicle(false, false, false, false, s.Vehicle());
}

// A line that comes back on during the hold restarts it: the clear needs a full hold of off from the last drop
void test_held_line_on_again_restarts_the_hold()
{
    InputSampler s;
    s.Begin(0, With(true, false, false, false));
    s.Sample(10, RawInputs{});
    s.Sample(10 + VEHICLE_MS, RawInputs{}); // debounced off at 40
    s.Sample(1500, With(true, false, false, false));
    s.Sample(1500 + VEHICLE_MS, With(true, false, false, false)); // debounced on again at 1530
    s.Sample(1600, RawInputs{});
    s.Sample(1600 + VEHICLE_MS, RawInputs{}); // debounced off at 1630
    s.Sample(1630 + HOLD_MS - 1, RawInputs{});
    AssertVehicle(true, false, false, false, s.Vehicle());
    s.Sample(1630 + HOLD_MS, RawInputs{});
    AssertVehicle(false, false, false, false, s.Vehicle());
}

// The lights line is not held: it follows the 30 ms debounce both ways
void test_lights_line_is_not_held()
{
    InputSampler s;
    s.Begin(0, With(false, false, false, true));
    s.Sample(100, RawInputs{});
    s.Sample(100 + VEHICLE_MS, RawInputs{});
    AssertVehicle(false, false, false, false, s.Vehicle());
    s.Sample(200, With(false, false, false, true));
    s.Sample(200 + VEHICLE_MS, With(false, false, false, true));
    AssertVehicle(false, false, false, true, s.Vehicle());
}

// Key present to not present: both read on during the hold and present wins (ResolveDisplay), then not present shows
void test_key_present_to_not_present_present_wins_during_the_hold()
{
    InputSampler s;
    s.Begin(0, With(true, false, false, false));
    const uint32_t swap = 100;
    const uint32_t off_at = swap + VEHICLE_MS;
    for (uint32_t t = swap; t < off_at + HOLD_MS; t += 10)
    {
        s.Sample(t, With(false, true, false, false));
        const auto request = clarity::core::ResolveDisplay(s.Vehicle(), false);
        TEST_ASSERT_EQUAL(OverridePanel::Key, request.panel);
        TEST_ASSERT_EQUAL(KeyState::Present, request.key);
    }
    s.Sample(off_at + HOLD_MS, With(false, true, false, false));
    AssertVehicle(false, true, false, false, s.Vehicle());
    const auto request = clarity::core::ResolveDisplay(s.Vehicle(), false);
    TEST_ASSERT_EQUAL(OverridePanel::Key, request.panel);
    TEST_ASSERT_EQUAL(KeyState::NotPresent, request.key);
}

// The hold is timed with unsigned subtraction, so it clears on time across the millis wrap
void test_line_hold_across_the_millis_wrap()
{
    InputSampler s;
    const uint32_t start = 0xFFFFFF00u;
    s.Begin(start, With(false, false, true, false));
    s.Sample(start + 10, RawInputs{});
    s.Sample(start + 10 + VEHICLE_MS, RawInputs{});
    s.Sample(start + 10 + VEHICLE_MS + HOLD_MS - 1, RawInputs{});
    AssertVehicle(false, false, true, false, s.Vehicle());
    s.Sample(start + 10 + VEHICLE_MS + HOLD_MS, RawInputs{});
    AssertVehicle(false, false, false, false, s.Vehicle());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_all_inactive_by_default);
    RUN_TEST(test_lines_active_at_boot_are_seen_at_once);
    RUN_TEST(test_vehicle_change_needs_the_debounce_period);
    RUN_TEST(test_vehicle_bounce_is_ignored);
    RUN_TEST(test_lines_are_independent);
    RUN_TEST(test_short_press_through_the_debounce);
    RUN_TEST(test_press_shorter_than_debounce_gives_nothing);
    RUN_TEST(test_long_press_fires_once_while_held);
    RUN_TEST(test_button_thresholds_can_change);
    RUN_TEST(test_button_held_at_boot_is_a_press_not_an_event);
    RUN_TEST(test_debug_edge_needs_three_stable_samples);
    RUN_TEST(test_debug_floating_line_gives_no_edge);
    RUN_TEST(test_debug_high_at_boot_is_not_an_edge_until_released);
    RUN_TEST(test_debug_each_new_press_is_one_edge);
    RUN_TEST(test_vehicle_debounce_across_the_millis_wrap);
    RUN_TEST(test_button_debounce_period_is_settable);
    RUN_TEST(test_button_debounce_does_not_touch_vehicle_lines);
    RUN_TEST(test_cancel_press_drops_the_press_in_progress);
    RUN_TEST(test_press_start_is_the_debounced_press_down_time);
    RUN_TEST(test_blinking_held_line_reads_steady_on);
    RUN_TEST(test_held_line_clears_after_off_for_the_hold);
    RUN_TEST(test_held_line_on_again_restarts_the_hold);
    RUN_TEST(test_lights_line_is_not_held);
    RUN_TEST(test_key_present_to_not_present_present_wins_during_the_hold);
    RUN_TEST(test_line_hold_across_the_millis_wrap);
    return UNITY_END();
}
