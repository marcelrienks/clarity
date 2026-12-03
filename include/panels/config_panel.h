#pragma once

#include "app/settings_service.h"
#include "clarity/core/config_menu.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/menu_wheel.h"
#include "ui/panel.h"

namespace clarity
{

/**
 * @class ConfigPanel
 * @brief The Config menu: draws a clarity::core::ConfigMenu and writes the values it asks for (Q-14)
 *
 * @details The menu state (three levels, the rows, the highlighted row and what a long press does) is in
 * `core::ConfigMenu`, which is host-tested; this class only draws it on a MenuWheel, logs the `[T]` lines and
 * hands a changed copy of the Settings to SettingsService::Update(), which saves it (the loop passes a changed
 * revision on to the consumers).
 *
 * @navigation Single button: short press highlights the next row, long press selects it
 */
class ConfigPanel : public Panel
{
  public:
    explicit ConfigPanel(SettingsService &settings);

    static constexpr const char *NAME = panel_names::CONFIG;

    /// Follows a theme change while the panel is open (the menu colours are set locally)
    void Update(uint32_t now) override;

    /// Short press highlights the next item; long press selects it. Returns ExitConfig when Exit is selected
    clarity::core::NavIntent OnButton(clarity::core::ButtonEvent event) override;

  protected:
    /// Shows the main menu: every visit starts at the top
    void Build(lv_obj_t *screen, Theme &theme) override;
    void OnExit() override;

  private:
    void ShowMenu();
    clarity::core::NavIntent HandleLongPress();
    void ApplyMenuBackground();
    void Write(const clarity::core::SettingField &field, size_t option);

    SettingsService &settings_;
    Theme *theme_ = nullptr; ///< Valid between Build() and OnExit()

    MenuWheel wheel_;
    clarity::core::ThemeId styled_theme_ = clarity::core::ThemeId::Day; ///< Theme the menu was coloured for

    clarity::core::ConfigMenu menu_;
};

} // namespace clarity
