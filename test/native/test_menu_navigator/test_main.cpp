#include <unity.h>

#include "clarity/core/menu_navigator.h"

using namespace clarity::core;

void setUp()
{
}
void tearDown()
{
}

void test_starts_at_main()
{
    MenuNavigator nav;
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Main), static_cast<int>(nav.Level()));
}

void test_back_from_options_returns_to_section_menu()
{
    MenuNavigator nav;
    TEST_ASSERT_TRUE(nav.EnterSection(2));
    TEST_ASSERT_TRUE(nav.OpenOptions(1));
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Options), static_cast<int>(nav.Level()));

    TEST_ASSERT_TRUE(nav.Back());
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Section), static_cast<int>(nav.Level()));
    TEST_ASSERT_EQUAL_UINT32(2, nav.Section());
}

void test_back_from_section_returns_to_main_menu()
{
    MenuNavigator nav;
    nav.EnterSection(1);
    TEST_ASSERT_TRUE(nav.Back());
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Main), static_cast<int>(nav.Level()));
}

void test_back_walks_two_levels_in_two_steps()
{
    MenuNavigator nav;
    nav.EnterSection(0);
    nav.OpenOptions(3);
    TEST_ASSERT_TRUE(nav.Back());
    TEST_ASSERT_TRUE(nav.Back());
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Main), static_cast<int>(nav.Level()));
}

void test_back_at_main_is_a_no_op()
{
    MenuNavigator nav;
    TEST_ASSERT_FALSE(nav.Back());
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Main), static_cast<int>(nav.Level()));
}

void test_moves_from_wrong_level_are_ignored()
{
    MenuNavigator nav;
    TEST_ASSERT_FALSE(nav.OpenOptions(0));
    nav.EnterSection(1);
    TEST_ASSERT_FALSE(nav.EnterSection(2));
    TEST_ASSERT_EQUAL_UINT32(1, nav.Section());
    nav.OpenOptions(0);
    TEST_ASSERT_FALSE(nav.OpenOptions(1));
    TEST_ASSERT_EQUAL_UINT32(0, nav.Item());
}

void test_reset_returns_to_main()
{
    MenuNavigator nav;
    nav.EnterSection(1);
    nav.OpenOptions(2);
    nav.Reset();
    TEST_ASSERT_EQUAL(static_cast<int>(MenuLevel::Main), static_cast<int>(nav.Level()));
    TEST_ASSERT_EQUAL_UINT32(0, nav.Section());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_at_main);
    RUN_TEST(test_back_from_options_returns_to_section_menu);
    RUN_TEST(test_back_from_section_returns_to_main_menu);
    RUN_TEST(test_back_walks_two_levels_in_two_steps);
    RUN_TEST(test_back_at_main_is_a_no_op);
    RUN_TEST(test_moves_from_wrong_level_are_ignored);
    RUN_TEST(test_reset_returns_to_main);
    return UNITY_END();
}
