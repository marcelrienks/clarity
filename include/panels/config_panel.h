#pragma once

#include "app/settings_service.h"
#include "clarity/core/config_menu.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/icon_view.h"
#include "ui/menu_wheel.h"
#include "ui/screen_panel.h"

namespace clarity
{

/**
 * @class ConfigPanel
 * @brief The Config menu: draws a clarity::core::ConfigMenu and writes the values it asks for
 *
 * @details The menu state (three levels, the rows, the highlighted row and what a long press does) is in
 * `core::ConfigMenu`, which is host-tested; this class only draws it on a MenuWheel, logs the `[T]` lines and
 * hands a changed copy of the Settings to SettingsService::Update(), which saves it (the loop passes a changed
 * revision on to the consumers).
 *
 * @navigation Config is the last screen. In view mode it shows the card (gear icon, `SETTINGS`, hint `long: open`) and the
 * menu is hidden. A long press activates it: the menu shows and, as in v2, short press highlights the next row and long
 * press selects it. Exit answers Deactivate, which returns to view mode. A notification closes the menu; every
 * choice is already saved.
 */
class ConfigPanel : public ScreenPanel
{
  public:
    explicit ConfigPanel(SettingsService &settings);

    static constexpr const char *NAME = panel_names::CONFIG;

    /// Follows a theme change while the panel is open (the menu colours are set locally)
    void Update(uint32_t now) override;

    /// Active mode only. Short press highlights the next item; long press selects it. Deactivate when Exit is
    /// selected
    clarity::core::ScreenAnswer OnActiveButton(const clarity::core::Press &press, uint32_t now) override;

  protected:
    /// Builds the menu and the view card; the mode decides which shows
    void Build(lv_obj_t *screen, Theme &theme) override;
    void OnExit() override;

    /// Active: the menu from its main menu, as when v2 entered Config. View: the card
    void OnModeChanged(clarity::core::ScreenMode mode) override;

  private:
    void ShowMenu();
    clarity::core::ScreenAnswer HandleLongPress();
    void ApplyMenuBackground();
    void Write(const clarity::core::SettingField &field, size_t option);

    SettingsService &settings_;
    Theme *theme_ = nullptr; ///< Valid between Build() and OnExit()

    MenuWheel wheel_;
    lv_obj_t *view_card_ = nullptr;                                     ///< The view mode layer; owned by screen_
    IconView view_icon_;
    lv_obj_t *view_title_ = nullptr;
    lv_obj_t *view_hint_ = nullptr;
    clarity::core::ThemeId styled_theme_ = clarity::core::ThemeId::Day; ///< Theme the menu was coloured for

    clarity::core::ConfigMenu menu_;
};

} // namespace clarity
