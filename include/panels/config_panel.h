#pragma once

#include "app/settings_service.h"
#include "clarity/core/menu_navigator.h"
#include "clarity/core/settings_menu.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/menu_wheel.h"
#include "ui/panel.h"

#include <string>
#include <vector>

namespace clarity
{

/**
 * @class ConfigPanel
 * @brief The Config menu: renders the SettingsMenu table and writes the chosen values (A-07, Q-14)
 *
 * @details Three levels (clarity::core::MenuNavigator): the main menu lists the sections and Exit; a section
 * lists its settings as `Label: value` rows and Back; a setting's option list marks the current value with `> `
 * and ends with Back. A toggle (Show Splash) flips on a long press instead of opening a list. Choosing an option
 * edits a copy of the Settings and hands it to SettingsService::Update(), which saves it; the loop passes a
 * changed revision on to the consumers. Back goes up one level (Q-09). The main menu also has a read-only
 * About list (version and build type, H-10).
 *
 * @navigation Single button: short press highlights the next row, long press selects it
 */
class ConfigPanel : public Panel
{
  public:
    explicit ConfigPanel(SettingsService &settings);

    static constexpr const char *NAME = panel_names::CONFIG;

    /// Follows a theme change while the panel is open (the menu colours are set locally, D-06)
    void Update(uint32_t now) override;

    /// Short press highlights the next item; long press selects it. Returns ExitConfig when Exit is selected
    clarity::core::NavIntent OnButton(clarity::core::ButtonEvent event) override;

  protected:
    /// Shows the main menu: every visit starts at the top
    void Build(lv_obj_t *screen, Theme &theme) override;
    void OnExit() override;

  private:
    enum class RowKind : uint8_t
    {
        Section,
        Setting,
        Option,
        Back,
        About,
        Info,
        Exit
    };

    struct Row
    {
        std::string label;
        RowKind kind;
        size_t index; ///< Section, field or option index, by kind
    };

    void ShowMenu(const std::string &title);
    void ApplyMenuBackground();
    void ShowMainMenu();
    void ShowSectionMenu();
    void ShowOptionsMenu();
    void ShowAboutMenu();
    void HandleShortPress();
    clarity::core::NavIntent HandleLongPress();
    void ChooseOption(size_t option);
    void Write(const clarity::core::SettingField &field, size_t option);

    const clarity::core::SettingSection &CurrentSection() const;
    const clarity::core::SettingField &CurrentField() const;

    SettingsService &settings_;
    Theme *theme_ = nullptr; ///< Valid between Build() and OnExit()

    MenuWheel wheel_;
    clarity::core::ThemeId styled_theme_ = clarity::core::ThemeId::Day; ///< Theme the menu was coloured for

    clarity::core::MenuNavigator nav_;
    std::vector<Row> rows_;
    size_t selected_ = 0;
    bool about_ = false; ///< The read-only About list is showing
};

} // namespace clarity
