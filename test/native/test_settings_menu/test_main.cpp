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
        TEST_ASSERT_TRUE(sec.fieldCount > 0);
        for (size_t f = 0; f < sec.fieldCount; ++f)
        {
            const SettingField &fld = sec.fields[f];
            TEST_ASSERT_NOT_NULL(fld.label);
            TEST_ASSERT_TRUE(fld.optionCount >= 2);
            for (size_t o = 0; o < fld.optionCount; ++o)
            {
                TEST_ASSERT_NOT_NULL(fld.optionLabels[o]);
            }
        }
    }
}

void test_set_then_get_round_trips_for_every_option()
{
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        for (size_t f = 0; f < sec.fieldCount; ++f)
        {
            const SettingField &fld = sec.fields[f];
            for (size_t o = 0; o < fld.optionCount; ++o)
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
        for (size_t f = 0; f < sec.fieldCount; ++f)
        {
            const SettingField &fld = sec.fields[f];
            Settings s;
            const size_t before = fld.get(s);
            TEST_ASSERT_FALSE(fld.set(s, fld.optionCount));
            TEST_ASSERT_EQUAL_UINT32(before, fld.get(s));
        }
    }
}

void test_defaults_are_offered()
{
    const Settings defaults;
    for (const SettingSection &sec : SETTINGS_MENU)
    {
        for (size_t f = 0; f < sec.fieldCount; ++f)
        {
            const SettingField &fld = sec.fields[f];
            TEST_ASSERT_TRUE_MESSAGE(fld.get(defaults) < fld.optionCount, fld.label);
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
        for (size_t f = 0; f < sec.fieldCount; ++f)
        {
            if (std::strcmp(sec.fields[f].label, label) == 0)
            {
                return &sec.fields[f];
            }
        }
    }
    return nullptr;
}

void test_default_panel_offers_only_oil_and_config()
{
    const SettingField *fld = Find("System", "Default Panel");
    TEST_ASSERT_NOT_NULL(fld);
    TEST_ASSERT_EQUAL_UINT32(2, fld->optionCount);
    Settings s;
    for (size_t o = 0; o < fld->optionCount; ++o)
    {
        TEST_ASSERT_TRUE(fld->set(s, o));
        TEST_ASSERT_TRUE(s.defaultPanel == PanelId::Oil || s.defaultPanel == PanelId::Config);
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
    TEST_ASSERT_FALSE(s.showSplash);
}

void test_pressure_and_temperature_write_separate_members()
{
    Settings s;
    TEST_ASSERT_TRUE(Find("Oil Press.", "Update Rate (ms)")->set(s, 0));
    TEST_ASSERT_EQUAL_UINT16(250, s.pressure.sampleMs);
    TEST_ASSERT_EQUAL_UINT16(500, s.temperature.sampleMs);
    TEST_ASSERT_TRUE(Find("Oil Press.", "Pressure Unit")->set(s, 1));
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Psi);
}

void test_numeric_labels_match_values()
{
    Settings s;
    const SettingField *fld = Find("Oil Temp.", "Calibration Offset");
    TEST_ASSERT_TRUE(fld->set(s, 2));
    TEST_ASSERT_EQUAL_STRING("-1.0", fld->optionLabels[2]);
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, s.temperature.offset);
    fld = Find("Display", "Brightness");
    TEST_ASSERT_TRUE(fld->set(s, 10));
    TEST_ASSERT_EQUAL_UINT8(100, s.brightnessPct);
    TEST_ASSERT_EQUAL_STRING("100%", fld->optionLabels[10]);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_sections_sorted_by_title);
    RUN_TEST(test_every_field_has_options_and_labels);
    RUN_TEST(test_set_then_get_round_trips_for_every_option);
    RUN_TEST(test_out_of_range_index_is_rejected_without_change);
    RUN_TEST(test_defaults_are_offered);
    RUN_TEST(test_default_panel_offers_only_oil_and_config);
    RUN_TEST(test_no_system_update_rate);
    RUN_TEST(test_show_splash_is_a_toggle);
    RUN_TEST(test_pressure_and_temperature_write_separate_members);
    RUN_TEST(test_numeric_labels_match_values);
    return UNITY_END();
}
