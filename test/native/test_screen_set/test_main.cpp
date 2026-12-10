#include <unity.h>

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
constexpr ScreenMask Bit(size_t index)
{
    return static_cast<ScreenMask>(1U << index);
}

/// A mask with every screen on, as the later phases will have it: Effective() would drop what is not implemented yet
constexpr ScreenMask kAll = ALL_SCREENS;
} // namespace

void test_the_order_is_fixed_and_config_has_no_bit()
{
    TEST_ASSERT_EQUAL_UINT(8, SCREEN_COUNT);
    TEST_ASSERT_EQUAL(PanelId::Oil, SCREEN_ORDER[0]);
    TEST_ASSERT_EQUAL(PanelId::LapTimer, SCREEN_ORDER[7]);
    TEST_ASSERT_EQUAL_UINT16(0, ScreenBit(PanelId::Config));
    TEST_ASSERT_EQUAL_UINT16(Bit(3), ScreenBit(PanelId::Temperature));
    TEST_ASSERT_EQUAL_UINT16(SCREEN_OIL, ScreenBit(PanelId::Oil));
}

void test_config_is_always_last_and_present()
{
    for (ScreenMask mask : {ScreenMask{0}, SCREEN_OIL, Bit(2), static_cast<ScreenMask>(Bit(1) | Bit(5)), kAll})
    {
        const ScreenOrder order = Order(mask);
        TEST_ASSERT_TRUE(order.count >= 1);
        TEST_ASSERT_EQUAL(PanelId::Config, order.screens[order.count - 1]);
        TEST_ASSERT_EQUAL_UINT(Count(mask), order.count);
    }
}

void test_order_follows_the_fixed_order_not_the_bit_set_order()
{
    const ScreenOrder order = Order(Bit(5) | Bit(1) | Bit(0));
    TEST_ASSERT_EQUAL_UINT(4, order.count);
    TEST_ASSERT_EQUAL(PanelId::Oil, order.screens[0]);
    TEST_ASSERT_EQUAL(PanelId::Readout, order.screens[1]);
    TEST_ASSERT_EQUAL(PanelId::Session, order.screens[2]);
    TEST_ASSERT_EQUAL(PanelId::Config, order.screens[3]);
}

void test_next_wraps_from_config_to_the_first()
{
    const ScreenMask mask = Bit(0) | Bit(4);
    TEST_ASSERT_EQUAL(PanelId::WarmUp, Next(mask, PanelId::Oil));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(mask, PanelId::WarmUp));
    TEST_ASSERT_EQUAL(PanelId::Oil, Next(mask, PanelId::Config));
}

void test_next_skips_disabled_screens()
{
    const ScreenMask mask = Bit(1) | Bit(6);
    TEST_ASSERT_EQUAL(PanelId::Stopwatch, Next(mask, PanelId::Readout));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(mask, PanelId::Stopwatch));
    TEST_ASSERT_EQUAL(PanelId::Readout, Next(mask, PanelId::Config));
}

void test_next_from_a_screen_that_is_no_longer_enabled()
{
    // A mask change while a screen is shown: the next enabled screen after its place follows
    TEST_ASSERT_EQUAL(PanelId::Session, Next(Bit(0) | Bit(5), PanelId::Pressure));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(Bit(0), PanelId::LapTimer));
}

void test_next_from_a_panel_that_is_not_a_screen_gives_the_first()
{
    TEST_ASSERT_EQUAL(PanelId::Readout, Next(Bit(1), PanelId::Error));
    TEST_ASSERT_EQUAL(PanelId::Readout, Next(Bit(1), PanelId::Splash));
}

void test_an_empty_mask_gives_config_alone()
{
    TEST_ASSERT_EQUAL_UINT(1, Count(0));
    TEST_ASSERT_EQUAL(PanelId::Config, First(0));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(0, PanelId::Config));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(0, PanelId::Oil));
}

void test_first_is_the_first_enabled_screen()
{
    TEST_ASSERT_EQUAL(PanelId::Temperature, First(Bit(3) | Bit(7)));
    TEST_ASSERT_EQUAL(PanelId::Oil, First(kAll));
}

void test_a_single_screen_cycles_with_config()
{
    TEST_ASSERT_EQUAL_UINT(2, Count(SCREEN_OIL));
    TEST_ASSERT_EQUAL(PanelId::Config, Next(SCREEN_OIL, PanelId::Oil));
    TEST_ASSERT_EQUAL(PanelId::Oil, Next(SCREEN_OIL, PanelId::Config));
}

void test_forced_oil_comes_first_even_when_the_stored_mask_has_none()
{
    const ScreenMask effective = Effective(0, SCREEN_OIL);
    TEST_ASSERT_EQUAL_UINT16(SCREEN_OIL, effective);
    TEST_ASSERT_EQUAL(PanelId::Oil, First(effective));
    TEST_ASSERT_EQUAL(PanelId::Oil, First(Effective(Bit(1), SCREEN_OIL)));
}

void test_effective_unions_stored_and_forced_and_drops_unimplemented_and_foreign_bits()
{
    TEST_ASSERT_EQUAL_UINT16(SCREEN_OIL, Effective(SCREEN_OIL, 0));
    TEST_ASSERT_EQUAL_UINT16(0, Effective(0, 0));
    // Only Oil has a panel so far; bits beyond SCREEN_ORDER are dropped too
    TEST_ASSERT_EQUAL_UINT16(SCREEN_OIL & IMPLEMENTED, Effective(0xFFFF, 0));
    TEST_ASSERT_EQUAL_UINT16(IMPLEMENTED, Effective(0xFFFF, 0xFFFF));
}

void test_is_screen_and_has_actions()
{
    TEST_ASSERT_TRUE(IsScreen(PanelId::Oil));
    TEST_ASSERT_TRUE(IsScreen(PanelId::LapTimer));
    TEST_ASSERT_TRUE(IsScreen(PanelId::Config));
    TEST_ASSERT_FALSE(IsScreen(PanelId::Splash));
    TEST_ASSERT_FALSE(IsScreen(PanelId::Error));
    TEST_ASSERT_FALSE(IsScreen(PanelId::Key));
    TEST_ASSERT_FALSE(IsScreen(PanelId::Lock));

    TEST_ASSERT_TRUE(HasActions(PanelId::Config));
    TEST_ASSERT_TRUE(HasActions(PanelId::Stopwatch));
    TEST_ASSERT_TRUE(HasActions(PanelId::LapTimer));
    TEST_ASSERT_FALSE(HasActions(PanelId::Oil));
    TEST_ASSERT_FALSE(HasActions(PanelId::Readout));
    TEST_ASSERT_FALSE(HasActions(PanelId::Session));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_the_order_is_fixed_and_config_has_no_bit);
    RUN_TEST(test_config_is_always_last_and_present);
    RUN_TEST(test_order_follows_the_fixed_order_not_the_bit_set_order);
    RUN_TEST(test_next_wraps_from_config_to_the_first);
    RUN_TEST(test_next_skips_disabled_screens);
    RUN_TEST(test_next_from_a_screen_that_is_no_longer_enabled);
    RUN_TEST(test_next_from_a_panel_that_is_not_a_screen_gives_the_first);
    RUN_TEST(test_an_empty_mask_gives_config_alone);
    RUN_TEST(test_first_is_the_first_enabled_screen);
    RUN_TEST(test_a_single_screen_cycles_with_config);
    RUN_TEST(test_forced_oil_comes_first_even_when_the_stored_mask_has_none);
    RUN_TEST(test_effective_unions_stored_and_forced_and_drops_unimplemented_and_foreign_bits);
    RUN_TEST(test_is_screen_and_has_actions);
    return UNITY_END();
}
