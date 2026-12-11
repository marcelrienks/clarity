#include "panels/config_panel.h"

#include <icons/gear_solid.h>

#include "definitions/constants.h"
#include "definitions/version.h"
#include "ui/notification_panel.h"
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

    ApplyMenuBackground();
    wheel_.Build(screen_, theme.Colors());

    // The view card: gear icon, title and hint, in the theme's text colours
    view_card_ = lv_obj_create(screen_);
    lv_obj_remove_style_all(view_card_);
    lv_obj_set_size(view_card_, LV_PCT(100), LV_PCT(100));
    lv_obj_clear_flag(view_card_, LV_OBJ_FLAG_SCROLLABLE);

    view_icon_.Build(view_card_, &gear_solid, LV_ALIGN_CENTER, 0, -36);
    view_icon_.SetColor(theme.Colors().menu_title);

    view_title_ = lv_label_create(view_card_);
    lv_obj_set_style_text_font(view_title_, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(view_title_, theme.Colors().menu_title, 0);
    lv_label_set_text_static(view_title_, ui_strings::config_ui::VIEW_LABEL);
    lv_obj_align(view_title_, LV_ALIGN_CENTER, 0, 14);

    view_hint_ = BuildNotificationHint(view_card_, ui_strings::config_ui::VIEW_HINT, theme.Colors());

    // Last, so the ring is drawn over the menu and the card
    BuildRing(theme.Colors());

    OnModeChanged(Mode());
}

void ConfigPanel::OnModeChanged(clarity::core::ScreenMode mode)
{
    const bool active = mode == clarity::core::ScreenMode::Active;
    if (active)
    {
        // Every activation starts at the main menu, on its first item
        menu_.Reset(settings_.Get());
        ShowMenu();
    }
    wheel_.SetVisible(active);
    if (active)
    {
        lv_obj_add_flag(view_card_, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_clear_flag(view_card_, LV_OBJ_FLAG_HIDDEN);
    }
}

void ConfigPanel::OnExit()
{
    theme_ = nullptr;
    view_card_ = nullptr;
    view_title_ = nullptr;
    view_hint_ = nullptr;
}

/// Follows a theme change while the panel is open. Otherwise static: updates are driven by button presses.
void ConfigPanel::Update(uint32_t now)
{
    if (!screen_)
    {
        return;
    }
    UpdateRing(now, theme_->Colors(), theme_->Active() != styled_theme_);
    if (theme_->Active() != styled_theme_)
    {
        ApplyMenuBackground();
        wheel_.Restyle(theme_->Colors());
        view_icon_.SetColor(theme_->Colors().menu_title);
        lv_obj_set_style_text_color(view_title_, theme_->Colors().menu_title, 0);
        lv_obj_set_style_text_color(view_hint_, theme_->Colors().menu_hint, 0);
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

clarity::core::ScreenAnswer ConfigPanel::OnActiveButton(const clarity::core::Press &press, uint32_t now)
{
    (void)now;
    if (press.event == clarity::core::ButtonEvent::Short)
    {
        // Highlights the next row, wrapping around at the end
        if (!menu_.Next())
        {
            log_w("No menu items available");
            return clarity::core::ScreenAnswer::Stay;
        }
        if (screen_)
        {
            wheel_.SetIndex(menu_.Selected());
        }
        log_t(test_events::CONFIGPANEL_OPTION_HIGHLIGHTED, menu_.Highlighted()->label.c_str());
        return clarity::core::ScreenAnswer::Stay;
    }
    if (press.event == clarity::core::ButtonEvent::Long)
    {
        return HandleLongPress();
    }
    return clarity::core::ScreenAnswer::Stay;
}

/// Runs the action of the highlighted row: enter a section, flip a toggle, open an option list, choose an option,
/// go back or exit. The menu has already moved; this writes the value it asks for, draws and logs
clarity::core::ScreenAnswer ConfigPanel::HandleLongPress()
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
            return clarity::core::ScreenAnswer::Deactivate;
        case MenuActionKind::None:
            break;
    }
    // NOLINTEND(bugprone-branch-clone)
    return clarity::core::ScreenAnswer::Stay;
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
