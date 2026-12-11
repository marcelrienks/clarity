#include <string>

#include <unity.h>

#include "clarity/core/config_menu.h"

using namespace clarity::core;

void setUp()
{
}
void tearDown()
{
}

namespace
{
constexpr MenuText kText{"Configuration", "About", "Exit", "Back", "> ", "  ", "v1.2", "test"};

constexpr size_t kButton = 0;
constexpr size_t kDisplay = 1;
constexpr size_t kOilPress = 2;
constexpr size_t kSystem = 5;

std::string Label(const ConfigMenu &menu, size_t row)
{
    return menu.Rows().at(row).label;
}

/// Highlights row `row` of the current menu (from the top), as repeated short presses would
void Highlight(ConfigMenu &menu, size_t row)
{
    while (menu.Selected() != row)
    {
        TEST_ASSERT_TRUE(menu.Next());
    }
}

MenuAction Enter(ConfigMenu &menu, const Settings &settings, size_t row)
{
    Highlight(menu, row);
    return menu.Activate(settings);
}
} // namespace

void test_main_menu_lists_the_sections_then_about_and_exit()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    TEST_ASSERT_EQUAL_STRING("Configuration", menu.Title().c_str());
    TEST_ASSERT_EQUAL_UINT32(SETTINGS_MENU_SECTIONS + 2, menu.Rows().size());
    for (size_t i = 0; i < SETTINGS_MENU_SECTIONS; ++i)
    {
        TEST_ASSERT_EQUAL_STRING(SETTINGS_MENU[i].title, Label(menu, i).c_str());
        TEST_ASSERT_EQUAL(MenuRowKind::Section, menu.Rows()[i].kind);
        TEST_ASSERT_EQUAL_UINT32(i, menu.Rows()[i].index);
    }
    TEST_ASSERT_EQUAL_STRING("About", Label(menu, SETTINGS_MENU_SECTIONS).c_str());
    TEST_ASSERT_EQUAL_STRING("Exit", Label(menu, SETTINGS_MENU_SECTIONS + 1).c_str());
    TEST_ASSERT_EQUAL(MenuLevel::Main, menu.Level());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_short_press_highlights_the_next_row_and_wraps()
{
    ConfigMenu menu(kText);
    menu.Reset(Settings{});
    const size_t rows = menu.Rows().size();
    for (size_t i = 1; i < rows; ++i)
    {
        TEST_ASSERT_TRUE(menu.Next());
        TEST_ASSERT_EQUAL_UINT32(i, menu.Selected());
    }
    TEST_ASSERT_TRUE(menu.Next());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_entering_a_section_lists_its_settings_with_their_values_then_back()
{
    ConfigMenu menu(kText);
    Settings s;
    s.brightness_pct = 70;
    menu.Reset(s);
    const MenuAction a = Enter(menu, s, kDisplay);
    TEST_ASSERT_EQUAL(MenuActionKind::EnteredSection, a.kind);
    TEST_ASSERT_EQUAL_STRING("Display", a.section->title);
    TEST_ASSERT_EQUAL(MenuLevel::Section, menu.Level());
    TEST_ASSERT_EQUAL_STRING("Display", menu.Title().c_str());
    TEST_ASSERT_EQUAL_UINT32(2, menu.Rows().size());
    TEST_ASSERT_EQUAL_STRING("Brightness: 70%", Label(menu, 0).c_str());
    TEST_ASSERT_EQUAL(MenuRowKind::Setting, menu.Rows()[0].kind);
    TEST_ASSERT_EQUAL_STRING("Back", Label(menu, 1).c_str());
    TEST_ASSERT_EQUAL(MenuRowKind::Back, menu.Rows()[1].kind);
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_a_menu_always_starts_on_its_first_row()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    menu.Next();
    menu.Next();
    Highlight(menu, kDisplay);
    menu.Activate(s);
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_a_setting_opens_its_option_list_with_the_current_value_marked()
{
    ConfigMenu menu(kText);
    Settings s;
    s.brightness_pct = 70;
    menu.Reset(s);
    Enter(menu, s, kDisplay);
    const MenuAction a = Enter(menu, s, 0);
    TEST_ASSERT_EQUAL(MenuActionKind::OpenedOptions, a.kind);
    TEST_ASSERT_EQUAL_STRING("Brightness", a.field->label);
    TEST_ASSERT_EQUAL(MenuLevel::Options, menu.Level());
    TEST_ASSERT_EQUAL_STRING("Brightness", menu.Title().c_str());
    TEST_ASSERT_EQUAL_UINT32(a.field->option_count + 1, menu.Rows().size());
    size_t marked = 0;
    for (size_t i = 0; i < a.field->option_count; ++i)
    {
        const std::string expected = std::string(i == 7 ? "> " : "  ") + a.field->option_labels[i];
        TEST_ASSERT_EQUAL_STRING(expected.c_str(), Label(menu, i).c_str());
        marked += Label(menu, i).rfind("> ", 0) == 0 ? 1 : 0;
        TEST_ASSERT_EQUAL(MenuRowKind::Option, menu.Rows()[i].kind);
    }
    TEST_ASSERT_EQUAL_UINT32(1, marked);
    TEST_ASSERT_EQUAL_STRING("Back", Label(menu, a.field->option_count).c_str());
}

void test_choosing_an_option_returns_to_the_section_menu_and_asks_for_the_write()
{
    ConfigMenu menu(kText);
    Settings s;
    menu.Reset(s);
    Enter(menu, s, kDisplay);
    Enter(menu, s, 0);
    const MenuAction a = Enter(menu, s, 3); // 30 %
    TEST_ASSERT_EQUAL(MenuActionKind::ChooseOption, a.kind);
    TEST_ASSERT_EQUAL_STRING("Brightness", a.field->label);
    TEST_ASSERT_EQUAL_UINT32(3, a.option);
    TEST_ASSERT_EQUAL_STRING("Display", a.section->title);
    TEST_ASSERT_EQUAL(MenuLevel::Section, menu.Level());

    // The panel writes the value, then refreshes: the row shows the new value, on the first row
    TEST_ASSERT_TRUE(a.field->set(s, a.option));
    menu.Refresh(s);
    TEST_ASSERT_EQUAL_STRING("Brightness: 30%", Label(menu, 0).c_str());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_a_toggle_flips_without_opening_a_list()
{
    ConfigMenu menu(kText);
    Settings s;
    s.show_splash = true;
    menu.Reset(s);
    Enter(menu, s, kSystem);
    TEST_ASSERT_EQUAL_STRING("Default Panel: Oil", Label(menu, 0).c_str());
    TEST_ASSERT_EQUAL_STRING("Show Splash: true", Label(menu, 1).c_str());

    MenuAction a = Enter(menu, s, 1);
    TEST_ASSERT_EQUAL(MenuActionKind::Toggle, a.kind);
    TEST_ASSERT_EQUAL(MenuLevel::Section, menu.Level());
    TEST_ASSERT_EQUAL_UINT32(1, a.option); // index 0 is true, so the flip is index 1 (false)
    TEST_ASSERT_TRUE(a.field->set(s, a.option));
    TEST_ASSERT_FALSE(s.show_splash);
    menu.Refresh(s);
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());

    a = Enter(menu, s, 1);
    TEST_ASSERT_EQUAL_UINT32(0, a.option);
    TEST_ASSERT_TRUE(a.field->set(s, a.option));
    TEST_ASSERT_TRUE(s.show_splash);
}

void test_back_goes_up_one_level_at_a_time()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    Enter(menu, s, kOilPress);
    Enter(menu, s, 1); // Update Rate
    TEST_ASSERT_EQUAL(MenuLevel::Options, menu.Level());

    MenuAction a = Enter(menu, s, menu.Rows().size() - 1);
    TEST_ASSERT_EQUAL(MenuActionKind::ReturnedToSection, a.kind);
    TEST_ASSERT_EQUAL_STRING("Oil Press.", a.section->title);
    TEST_ASSERT_EQUAL(MenuLevel::Section, menu.Level());
    TEST_ASSERT_EQUAL_STRING("Oil Press.", menu.Title().c_str());

    a = Enter(menu, s, menu.Rows().size() - 1);
    TEST_ASSERT_EQUAL(MenuActionKind::ReturnedToMain, a.kind);
    TEST_ASSERT_EQUAL(MenuLevel::Main, menu.Level());
    TEST_ASSERT_EQUAL_STRING("Configuration", menu.Title().c_str());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
}

void test_exit_is_the_last_row_of_the_main_menu()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    const MenuAction a = Enter(menu, s, menu.Rows().size() - 1);
    TEST_ASSERT_EQUAL(MenuActionKind::Exit, a.kind);
}

// The main menu has no Back row (Exit is its last row), so Exit is the only way out: ConfigPanel answers
// Deactivate to it (V-03). Back from any deeper level never leaves the menu
void test_back_below_the_main_menu_never_exits()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    MenuAction a = Enter(menu, s, 0); // the first section
    TEST_ASSERT_EQUAL(MenuActionKind::EnteredSection, a.kind);
    a = Enter(menu, s, menu.Rows().size() - 1); // its Back
    TEST_ASSERT_EQUAL(MenuActionKind::ReturnedToMain, a.kind);
    for (const MenuRow &row : menu.Rows())
    {
        TEST_ASSERT_NOT_EQUAL(MenuRowKind::Back, row.kind);
    }
}

// Every activation of the Config screen starts at the main menu, first row (Reset)
void test_reset_returns_to_the_main_menu_row_0()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    Enter(menu, s, 0);
    menu.Next();
    TEST_ASSERT_EQUAL(MenuLevel::Section, menu.Level());
    menu.Reset(s);
    TEST_ASSERT_EQUAL(MenuLevel::Main, menu.Level());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());
    TEST_ASSERT_EQUAL_STRING("Configuration", menu.Title().c_str());
}

void test_about_shows_version_and_build_read_only_then_back_to_main()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    MenuAction a = Enter(menu, s, SETTINGS_MENU_SECTIONS);
    TEST_ASSERT_EQUAL(MenuActionKind::OpenedAbout, a.kind);
    TEST_ASSERT_TRUE(menu.ShowingAbout());
    TEST_ASSERT_EQUAL_STRING("About", menu.Title().c_str());
    TEST_ASSERT_EQUAL_UINT32(3, menu.Rows().size());
    TEST_ASSERT_EQUAL_STRING("Version: v1.2", Label(menu, 0).c_str());
    TEST_ASSERT_EQUAL_STRING("Build: test", Label(menu, 1).c_str());
    TEST_ASSERT_EQUAL(MenuRowKind::Info, menu.Rows()[0].kind);

    // An info row does nothing
    a = Enter(menu, s, 0);
    TEST_ASSERT_EQUAL(MenuActionKind::None, a.kind);
    TEST_ASSERT_TRUE(menu.ShowingAbout());

    a = Enter(menu, s, 2);
    TEST_ASSERT_EQUAL(MenuActionKind::ReturnedToMain, a.kind);
    TEST_ASSERT_FALSE(menu.ShowingAbout());
    TEST_ASSERT_EQUAL_STRING("Configuration", menu.Title().c_str());
}

void test_reset_returns_to_the_main_menu_from_anywhere()
{
    ConfigMenu menu(kText);
    const Settings s;
    menu.Reset(s);
    Enter(menu, s, kButton);
    Enter(menu, s, 0);
    TEST_ASSERT_EQUAL(MenuLevel::Options, menu.Level());
    menu.Reset(s);
    TEST_ASSERT_EQUAL(MenuLevel::Main, menu.Level());
    TEST_ASSERT_EQUAL_UINT32(0, menu.Selected());

    Enter(menu, s, SETTINGS_MENU_SECTIONS);
    menu.Reset(s);
    TEST_ASSERT_FALSE(menu.ShowingAbout());
}

void test_a_value_outside_the_option_list_shows_a_question_mark()
{
    ConfigMenu menu(kText);
    Settings s;
    s.brightness_pct = 55; // not an option
    menu.Reset(s);
    Enter(menu, s, kDisplay);
    TEST_ASSERT_EQUAL_STRING("Brightness: ?", Label(menu, 0).c_str());
}

void test_every_section_opens_and_every_option_list_has_one_marked_value()
{
    const Settings s;
    for (size_t sec = 0; sec < SETTINGS_MENU_SECTIONS; ++sec)
    {
        ConfigMenu menu(kText);
        menu.Reset(s);
        Enter(menu, s, sec);
        TEST_ASSERT_EQUAL_UINT32(SETTINGS_MENU[sec].field_count + 1, menu.Rows().size());
        for (size_t f = 0; f < SETTINGS_MENU[sec].field_count; ++f)
        {
            if (SETTINGS_MENU[sec].fields[f].toggle)
            {
                continue;
            }
            ConfigMenu m2(kText);
            m2.Reset(s);
            Enter(m2, s, sec);
            Enter(m2, s, f);
            size_t marked = 0;
            for (const MenuRow &row : m2.Rows())
            {
                marked += row.kind == MenuRowKind::Option && row.label.rfind("> ", 0) == 0 ? 1 : 0;
            }
            TEST_ASSERT_EQUAL_UINT32(1, marked);
        }
    }
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_main_menu_lists_the_sections_then_about_and_exit);
    RUN_TEST(test_short_press_highlights_the_next_row_and_wraps);
    RUN_TEST(test_entering_a_section_lists_its_settings_with_their_values_then_back);
    RUN_TEST(test_a_menu_always_starts_on_its_first_row);
    RUN_TEST(test_a_setting_opens_its_option_list_with_the_current_value_marked);
    RUN_TEST(test_choosing_an_option_returns_to_the_section_menu_and_asks_for_the_write);
    RUN_TEST(test_a_toggle_flips_without_opening_a_list);
    RUN_TEST(test_back_goes_up_one_level_at_a_time);
    RUN_TEST(test_exit_is_the_last_row_of_the_main_menu);
    RUN_TEST(test_back_below_the_main_menu_never_exits);
    RUN_TEST(test_reset_returns_to_the_main_menu_row_0);
    RUN_TEST(test_about_shows_version_and_build_read_only_then_back_to_main);
    RUN_TEST(test_reset_returns_to_the_main_menu_from_anywhere);
    RUN_TEST(test_a_value_outside_the_option_list_shows_a_question_mark);
    RUN_TEST(test_every_section_opens_and_every_option_list_has_one_marked_value);
    return UNITY_END();
}
