#include <cstring>

#include <unity.h>

#include "clarity/core/settings_menu.h"

using namespace clarity::core;

void setUp()
{
}
void tearDown()
{
}

void test_sections_sorted_by_title()
{
    TEST_ASSERT_EQUAL_UINT32(6, SETTINGS_MENU_SECTIONS);
    for (size_t i = 1; i < SETTINGS_MENU_SECTIONS; ++i)
    {
        TEST_ASSERT_TRUE(std::strcmp(SETTINGS_MENU[i - 1].title, SETTINGS_MENU[i].title) < 0);
    }
}

void test_every_field_has_options_and_labels()
{
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        TEST_ASSERT_TRUE(sec.field_count > 0);
        for (size_t f = 0; f < sec.field_count; ++f)
        {
            const SettingField &fld = sec.fields[f];
            TEST_ASSERT_NOT_NULL(fld.label);
            TEST_ASSERT_TRUE(fld.option_count >= 2);
            for (size_t o = 0; o < fld.option_count; ++o)
            {
                TEST_ASSERT_NOT_NULL(fld.option_labels[o]);
            }
        }
    }
}

void test_set_then_get_round_trips_for_every_option()
{
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        for (size_t f = 0; f < sec.field_count; ++f)
        {
            const SettingField &fld = sec.fields[f];
            for (size_t o = 0; o < fld.option_count; ++o)
            {
                Settings s;
                TEST_ASSERT_TRUE(fld.set(s, o));
                TEST_ASSERT_EQUAL_UINT32(o, fld.get(s));
            }
        }
    }
}

void test_out_of_range_index_is_rejected_without_change()
{
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        for (size_t f = 0; f < sec.field_count; ++f)
        {
            const SettingField &fld = sec.fields[f];
            Settings s;
            const size_t before = fld.get(s);
            TEST_ASSERT_FALSE(fld.set(s, fld.option_count));
            TEST_ASSERT_EQUAL_UINT32(before, fld.get(s));
        }
    }
}

void test_defaults_are_offered()
{
    const Settings defaults;
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        for (size_t f = 0; f < sec.field_count; ++f)
        {
            const SettingField &fld = sec.fields[f];
            TEST_ASSERT_TRUE_MESSAGE(fld.get(defaults) < fld.option_count, fld.label);
        }
    }
}

static const SettingField *Find(const char *section, const char *label)
{
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        if (std::strcmp(sec.title, section) != 0)
        {
            continue;
        }
        for (size_t f = 0; f < sec.field_count; ++f)
        {
            if (std::strcmp(sec.fields[f].label, label) == 0)
            {
                return &sec.fields[f];
            }
        }
    }
    return nullptr;
}

void test_system_rows_are_show_splash_only()
{
    TEST_ASSERT_NULL(Find("System", "Default Panel")); // removed in v2.1 (Q-43)
    const SettingField *fld = Find("System", "Show Splash");
    TEST_ASSERT_NOT_NULL(fld);
    TEST_ASSERT_TRUE(fld->toggle);
    for (const auto &sec : SETTINGS_MENU)
    {
        if (std::strcmp(sec.title, "System") == 0)
        {
            TEST_ASSERT_EQUAL_UINT32(1, sec.field_count);
        }
    }
}

void test_no_system_update_rate()
{
    TEST_ASSERT_NULL(Find("System", "Update Rate"));
    TEST_ASSERT_NOT_NULL(Find("Oil Press.", "Update Rate (ms)"));
}

void test_show_splash_is_a_toggle()
{
    const SettingField *fld = Find("System", "Show Splash");
    TEST_ASSERT_NOT_NULL(fld);
    TEST_ASSERT_TRUE(fld->toggle);
    Settings s;
    TEST_ASSERT_TRUE(fld->set(s, 1));
    TEST_ASSERT_FALSE(s.show_splash);
}

void test_pressure_and_temperature_write_separate_members()
{
    Settings s;
    TEST_ASSERT_TRUE(Find("Oil Press.", "Update Rate (ms)")->set(s, 0));
    TEST_ASSERT_EQUAL_UINT16(250, s.pressure.sample_ms);
    TEST_ASSERT_EQUAL_UINT16(500, s.temperature.sample_ms);
    TEST_ASSERT_TRUE(Find("Oil Press.", "Pressure Unit")->set(s, 1));
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Psi);
}

void test_numeric_labels_match_values()
{
    Settings s;
    const SettingField *fld = Find("Oil Temp.", "Calibration Offset");
    TEST_ASSERT_TRUE(fld->set(s, 2));
    TEST_ASSERT_EQUAL_STRING("-1.0", fld->option_labels[2]);
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, s.temperature.offset);
    fld = Find("Display", "Brightness");
    TEST_ASSERT_TRUE(fld->set(s, 10));
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness_pct);
    TEST_ASSERT_EQUAL_STRING("100%", fld->option_labels[10]);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_sections_sorted_by_title);
    RUN_TEST(test_every_field_has_options_and_labels);
    RUN_TEST(test_set_then_get_round_trips_for_every_option);
    RUN_TEST(test_out_of_range_index_is_rejected_without_change);
    RUN_TEST(test_defaults_are_offered);
    RUN_TEST(test_system_rows_are_show_splash_only);
    RUN_TEST(test_no_system_update_rate);
    RUN_TEST(test_show_splash_is_a_toggle);
    RUN_TEST(test_pressure_and_temperature_write_separate_members);
    RUN_TEST(test_numeric_labels_match_values);
    return UNITY_END();
}
