#include "panels/config_panel.h"
#include "definitions/constants.h"
#include "definitions/version.h"
#include "ui/theme.h"
#include "utilities/logging.h"

namespace clarity
{

using clarity::core::MenuActionKind;
using clarity::core::SettingField;

namespace
{
clarity::core::MenuText MakeMenuText()
{
    return {ui_strings::menu_labels::CONFIGURATION,
            ui_strings::menu_labels::ABOUT,
            ui_strings::menu_labels::EXIT,
            ui_strings::menu_labels::BACK,
            ui_strings::config_ui::SELECTED_MENU_PREFIX,
            ui_strings::config_ui::UNSELECTED_MENU_PREFIX,
            build_info::VERSION,
            build_info::TYPE};
}
} // namespace

ConfigPanel::ConfigPanel(SettingsService &settings) : settings_(settings), menu_(MakeMenuText())
{
}

void ConfigPanel::Build(lv_obj_t *screen, Theme &theme)
{
    (void)screen; // the panel's own screen_ is used
    theme_ = &theme;

    // Every visit starts at the main menu, on its first item
    menu_.Reset(settings_.Get());

    ApplyMenuBackground();
    wheel_.Build(screen_, theme.Colors());

    ShowMenu();
}

void ConfigPanel::OnExit()
{
    theme_ = nullptr;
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

/// Draws the menu: its title and rows, with the highlighted row selected
void ConfigPanel::ShowMenu()
{
    if (!screen_)
    {
        return;
    }

    std::vector<std::string> labels;
    labels.reserve(menu_.Rows().size());
    for (const clarity::core::MenuRow &row : menu_.Rows())
    {
        labels.push_back(row.label);
    }

    wheel_.SetTitle(menu_.Title());
    wheel_.SetItems(labels);
    wheel_.SetIndex(menu_.Selected());
}

/// Gives the screen the theme's menu background (dark red at night instead of black)
void ConfigPanel::ApplyMenuBackground()
{
    styled_theme_ = theme_->Active();
    lv_obj_set_style_bg_color(screen_, theme_->Colors().menu_background, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen_, LV_OPA_COVER, LV_PART_MAIN);
}

clarity::core::NavIntent ConfigPanel::OnButton(clarity::core::ButtonEvent event)
{
    if (event == clarity::core::ButtonEvent::Short)
    {
        // Highlights the next row, wrapping around at the end
        if (!menu_.Next())
        {
            log_w("No menu items available");
            return clarity::core::NavIntent::None;
        }
        if (screen_)
        {
            wheel_.SetIndex(menu_.Selected());
        }
        log_t(test_events::CONFIGPANEL_OPTION_HIGHLIGHTED, menu_.Highlighted()->label.c_str());
        return clarity::core::NavIntent::None;
    }
    if (event == clarity::core::ButtonEvent::Long)
    {
        return HandleLongPress();
    }
    return clarity::core::NavIntent::None;
}

/// Runs the action of the highlighted row: enter a section, flip a toggle, open an option list, choose an option,
/// go back or exit. The menu has already moved; this writes the value it asks for, draws and logs
clarity::core::NavIntent ConfigPanel::HandleLongPress()
{
    const clarity::core::MenuAction action = menu_.Activate(settings_.Get());

    // NOLINTBEGIN(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
    switch (action.kind)
    {
        case MenuActionKind::EnteredSection:
            ShowMenu();
            log_t(test_events::CONFIGPANEL_SECTION_MENU_LOADED, action.section->title);
            break;
        case MenuActionKind::Toggle:
            Write(*action.field, action.option);
            menu_.Refresh(settings_.Get());
            ShowMenu();
            break;
        case MenuActionKind::OpenedOptions:
            ShowMenu();
            log_t(test_events::CONFIGPANEL_OPTIONS_MENU_FOR_LOADED, action.field->label);
            break;
        case MenuActionKind::ChooseOption:
            log_t(test_events::CONFIGPANEL_APPLYING_SETTING, action.field->label,
                  action.field->option_labels[action.option]);
            Write(*action.field, action.option);
            menu_.Refresh(settings_.Get());
            ShowMenu();
            log_t(test_events::CONFIGPANEL_RETURNED_TO_SECTION_MENU, action.section->title);
            break;
        case MenuActionKind::OpenedAbout:
            ShowMenu();
            log_t(test_events::CONFIGPANEL_ABOUT_LOADED);
            break;
        case MenuActionKind::ReturnedToSection:
            ShowMenu();
            log_t(test_events::CONFIGPANEL_RETURNED_TO_SECTION_MENU, action.section->title);
            break;
        case MenuActionKind::ReturnedToMain:
            ShowMenu();
            break;
        case MenuActionKind::Exit:
            log_t(test_events::CONFIGPANEL_EXECUTING_EXIT_FUNCTION);
            return clarity::core::NavIntent::ExitConfig;
        case MenuActionKind::None:
            break;
    }
    // NOLINTEND(bugprone-branch-clone)
    return clarity::core::NavIntent::None;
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

} // namespace clarity
