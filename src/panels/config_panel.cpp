#include "panels/config_panel.h"
#include "definitions/constants.h"
#include "definitions/version.h"
#include "ui/theme.h"
#include "utilities/logging.h"

using clarity::core::MenuLevel;
using clarity::core::SettingField;
using clarity::core::SettingSection;

ConfigPanel::ConfigPanel(SettingsService &settings) : settings_(settings)
{
}

void ConfigPanel::Build(lv_obj_t *screen, Theme &theme)
{
    (void)screen; // the panel's own screen_ is used
    theme_ = &theme;

    // Every visit starts at the main menu, on its first item
    nav_.Reset();
    about_ = false;

    ApplyMenuBackground();
    wheel_.Build(screen_, theme.Colors());

    ShowMainMenu();
}

void ConfigPanel::OnExit()
{
    theme_ = nullptr;
    rows_.clear();
}

/// Follows a theme change while the panel is open. Otherwise static: updates are driven by button presses.
void ConfigPanel::Update(uint32_t now)
{
    (void)now;
    if (screen_ && theme_->Active() != styled_theme_)
    {
        ApplyMenuBackground();
        wheel_.Restyle(theme_->Colors());
    }
}

/// Shows rows_ under a title, selecting the first row
void ConfigPanel::ShowMenu(const std::string &title)
{
    selected_ = 0;
    if (!screen_)
    {
        return;
    }

    std::vector<std::string> labels;
    labels.reserve(rows_.size());
    for (const Row &row : rows_)
    {
        labels.push_back(row.label);
    }

    wheel_.SetTitle(title);
    wheel_.SetItems(labels);
    wheel_.SetIndex(0);
}

/// Gives the screen the theme's menu background (dark red at night instead of black)
void ConfigPanel::ApplyMenuBackground()
{
    styled_theme_ = theme_->Active();
    lv_obj_set_style_bg_color(screen_, theme_->Colors().menuBackground, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen_, LV_OPA_COVER, LV_PART_MAIN);
}

const SettingSection &ConfigPanel::CurrentSection() const
{
    return clarity::core::SETTINGS_MENU[nav_.Section()];
}

const SettingField &ConfigPanel::CurrentField() const
{
    return CurrentSection().fields[nav_.Item()];
}

// ========== Button handling ==========

clarity::core::NavIntent ConfigPanel::OnButton(clarity::core::ButtonEvent event)
{
    if (event == clarity::core::ButtonEvent::Short)
    {
        HandleShortPress();
        return clarity::core::NavIntent::None;
    }
    if (event == clarity::core::ButtonEvent::Long)
    {
        return HandleLongPress();
    }
    return clarity::core::NavIntent::None;
}

/// Highlights the next row, wrapping around at the end
void ConfigPanel::HandleShortPress()
{
    if (rows_.empty())
    {
        log_w("No menu items available");
        return;
    }

    selected_ = (selected_ + 1) % rows_.size();
    if (screen_)
    {
        wheel_.SetIndex(selected_);
    }

    log_t(test_events::CONFIGPANEL_OPTION_HIGHLIGHTED, rows_[selected_].label.c_str());
}

/// Runs the action of the highlighted row: enter a section, flip a toggle, open an option list, choose an option,
/// go back or exit
clarity::core::NavIntent ConfigPanel::HandleLongPress()
{
    if (selected_ >= rows_.size())
    {
        log_w("Invalid menu index: %zu", selected_);
        return clarity::core::NavIntent::None;
    }

    // A copy: entering a menu rebuilds rows_
    const Row row = rows_[selected_];

    switch (row.kind)
    {
        case RowKind::Section:
            nav_.EnterSection(row.index);
            log_t(test_events::CONFIGPANEL_ENTERING_SECTION, CurrentSection().title);
            ShowSectionMenu();
            log_t(test_events::CONFIGPANEL_SECTION_MENU_LOADED, CurrentSection().title);
            break;
        case RowKind::Setting:
        {
            const SettingField &field = CurrentSection().fields[row.index];
            if (field.toggle)
            {
                const size_t current = field.get(settings_.Get());
                Write(field, current == 0 ? 1 : 0);
                ShowSectionMenu();
                break;
            }
            nav_.OpenOptions(row.index);
            ShowOptionsMenu();
            log_t(test_events::CONFIGPANEL_OPTIONS_MENU_FOR_LOADED, field.label);
            break;
        }
        case RowKind::Option:
            ChooseOption(row.index);
            break;
        case RowKind::About:
            about_ = true;
            ShowAboutMenu();
            log_t(test_events::CONFIGPANEL_ABOUT_LOADED);
            break;
        case RowKind::Info:
            break;
        case RowKind::Back:
            if (about_)
            {
                about_ = false;
                ShowMainMenu();
                break;
            }
            // One level up (Q-09): option list to its section menu, section menu to the main menu
            nav_.Back();
            if (nav_.Level() == MenuLevel::Section)
            {
                ShowSectionMenu();
                log_t(test_events::CONFIGPANEL_RETURNED_TO_SECTION_MENU, CurrentSection().title);
            }
            else
            {
                ShowMainMenu();
            }
            break;
        case RowKind::Exit:
            log_t(test_events::CONFIGPANEL_EXECUTING_EXIT_FUNCTION);
            return clarity::core::NavIntent::ExitConfig;
    }
    return clarity::core::NavIntent::None;
}

/// Stores the chosen option and returns to the section menu
void ConfigPanel::ChooseOption(size_t option)
{
    const SettingField &field = CurrentField();
    log_t(test_events::CONFIGPANEL_APPLYING_SETTING, field.label, field.optionLabels[option]);
    Write(field, option);
    nav_.Back();
    ShowSectionMenu();
    log_t(test_events::CONFIGPANEL_RETURNED_TO_SECTION_MENU, CurrentSection().title);
}

/// Sets one field on a copy of the settings and hands the copy to the service, which saves it
void ConfigPanel::Write(const SettingField &field, size_t option)
{
    clarity::core::Settings updated = settings_.Get();
    if (!field.set(updated, option))
    {
        log_e("ConfigPanel: option %zu is out of range for %s", option, field.label);
        return;
    }
    settings_.Update(updated);
}

// ========== Menu levels ==========

/// The sections, in the table's (sorted) order, then Exit
void ConfigPanel::ShowMainMenu()
{
    rows_.clear();
    for (size_t i = 0; i < clarity::core::SETTINGS_MENU_SECTIONS; ++i)
    {
        rows_.push_back({clarity::core::SETTINGS_MENU[i].title, RowKind::Section, i});
    }
    rows_.push_back({ui_strings::menu_labels::ABOUT, RowKind::About, 0});
    rows_.push_back({ui_strings::menu_labels::EXIT, RowKind::Exit, 0});

    ShowMenu(ui_strings::menu_labels::CONFIGURATION);
}

/// The section's settings as `Label: value` rows, then Back
void ConfigPanel::ShowSectionMenu()
{
    const SettingSection &section = CurrentSection();
    const clarity::core::Settings &settings = settings_.Get();

    rows_.clear();
    for (size_t i = 0; i < section.fieldCount; ++i)
    {
        const SettingField &field = section.fields[i];
        const size_t current = field.get(settings);
        const char *value = current < field.optionCount ? field.optionLabels[current] : "?";
        rows_.push_back({std::string(field.label) + ": " + value, RowKind::Setting, i});
    }
    rows_.push_back({ui_strings::menu_labels::BACK, RowKind::Back, 0});

    ShowMenu(section.title);
}

/// The setting's choices, the current one marked with `> `, then Back
void ConfigPanel::ShowOptionsMenu()
{
    const SettingField &field = CurrentField();
    const size_t current = field.get(settings_.Get());

    rows_.clear();
    for (size_t i = 0; i < field.optionCount; ++i)
    {
        const char *prefix =
            i == current ? ui_strings::config_ui::SELECTED_MENU_PREFIX : ui_strings::config_ui::UNSELECTED_MENU_PREFIX;
        rows_.push_back({std::string(prefix) + field.optionLabels[i], RowKind::Option, i});
    }
    rows_.push_back({ui_strings::menu_labels::BACK, RowKind::Back, 0});

    ShowMenu(field.label);
}

/// Version and build type as read-only rows, then Back
void ConfigPanel::ShowAboutMenu()
{
    rows_.clear();
    rows_.push_back({std::string("Version: ") + build_info::VERSION, RowKind::Info, 0});
    rows_.push_back({std::string("Build: ") + build_info::TYPE, RowKind::Info, 0});
    rows_.push_back({ui_strings::menu_labels::BACK, RowKind::Back, 0});

    ShowMenu(ui_strings::menu_labels::ABOUT);
}
