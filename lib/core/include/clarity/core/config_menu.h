#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "clarity/core/menu_navigator.h"
#include "clarity/core/settings.h"
#include "clarity/core/settings_menu.h"

namespace clarity::core
{
/// Fixed texts the menu shows; the firmware supplies them (they are display strings, not logic)
struct MenuText
{
    const char *title;             ///< Title of the main menu
    const char *about;             ///< Main menu row that opens the About list
    const char *exit;              ///< Main menu row that leaves Config
    const char *back;              ///< Last row of every other menu
    const char *selected_prefix;   ///< In front of the current option of an option list
    const char *unselected_prefix; ///< In front of the other options
    const char *version;           ///< Shown on the About list
    const char *build;             ///< Shown on the About list
};

enum class MenuRowKind : uint8_t
{
    Section, ///< A section of the main menu; `index` is the section
    Setting, ///< A setting of a section menu; `index` is the field
    Option,  ///< An option of an option list; `index` is the option
    Back,
    About,
    Info, ///< A read-only About row
    Exit
};

struct MenuRow
{
    std::string label;
    MenuRowKind kind;
    size_t index; ///< Section, field or option index, by kind
};

/// What a long press did, for the panel to act on and log. Navigation has already happened.
enum class MenuActionKind : uint8_t
{
    None,
    EnteredSection,    ///< `section` was entered
    OpenedOptions,     ///< the option list of `field` was opened
    Toggle,            ///< flip `field` to `option`; write it, then call Refresh()
    ChooseOption,      ///< write `option` to `field`, then call Refresh(); the menu is back at the section menu
    OpenedAbout,       ///< the About list is showing
    ReturnedToSection, ///< back from an option list to the section menu of `section`
    ReturnedToMain,    ///< back to the main menu
    Exit               ///< leave Config
};

struct MenuAction
{
    MenuActionKind kind = MenuActionKind::None;
    const SettingSection *section = nullptr;
    const SettingField *field = nullptr;
    size_t option = 0;
};

/// The state of the Config menu with no LVGL: which menu is showing, its rows and the highlighted row. The panel
/// only draws it and writes the values it asks for (docs/architecture.md, Settings).
///
/// Three levels (`MenuNavigator`): the main menu lists the sections, About and Exit; a section lists its settings
/// as `Label: value` rows and Back; a setting's option list marks the current value and ends with Back. A toggle
/// flips on a long press instead of opening a list. About is a read-only list off the main menu. Every menu
/// starts with its first row highlighted. A short press highlights the next row (Next(), wrapping), a long press
/// runs the highlighted row's action (Activate()).
class ConfigMenu
{
  public:
    explicit ConfigMenu(const MenuText &text) : text_(text)
    {
    }

    /// Back to the main menu, as when the panel is entered
    void Reset(const Settings &settings)
    {
        nav_.Reset();
        about_ = false;
        Rebuild(settings);
    }

    /// Rebuilds the rows of the menu that is showing from the settings, highlighting the first row. Call after
    /// writing a value for a Toggle or ChooseOption action
    void Refresh(const Settings &settings)
    {
        Rebuild(settings);
    }

    const std::string &Title() const noexcept
    {
        return title_;
    }

    const std::vector<MenuRow> &Rows() const noexcept
    {
        return rows_;
    }

    size_t Selected() const noexcept
    {
        return selected_;
    }

    MenuLevel Level() const noexcept
    {
        return nav_.Level();
    }

    bool ShowingAbout() const noexcept
    {
        return about_;
    }

    /// The highlighted row, or nullptr when the menu has none
    const MenuRow *Highlighted() const noexcept
    {
        return selected_ < rows_.size() ? &rows_[selected_] : nullptr;
    }

    /// Highlights the next row, wrapping at the end. False when there are no rows
    bool Next() noexcept
    {
        if (rows_.empty())
        {
            return false;
        }
        selected_ = (selected_ + 1) % rows_.size();
        return true;
    }

    /// Runs the action of the highlighted row
    MenuAction Activate(const Settings &settings)
    {
        const MenuRow *highlighted = Highlighted();
        if (highlighted == nullptr)
        {
            return {};
        }
        // A copy: entering a menu rebuilds rows_
        const MenuRow row = *highlighted;

        switch (row.kind)
        {
            case MenuRowKind::Section:
                nav_.EnterSection(row.index);
                Rebuild(settings);
                return {MenuActionKind::EnteredSection, &CurrentSection(), nullptr, 0};
            case MenuRowKind::Setting:
            {
                const SettingField &field = CurrentSection().fields[row.index];
                if (field.toggle)
                {
                    return {MenuActionKind::Toggle, &CurrentSection(), &field, field.get(settings) == 0 ? 1U : 0U};
                }
                nav_.OpenOptions(row.index);
                Rebuild(settings);
                return {MenuActionKind::OpenedOptions, &CurrentSection(), &field, 0};
            }
            case MenuRowKind::Option:
            {
                const SettingField &field = CurrentField();
                nav_.Back();
                Rebuild(settings);
                return {MenuActionKind::ChooseOption, &CurrentSection(), &field, row.index};
            }
            case MenuRowKind::About:
                about_ = true;
                Rebuild(settings);
                return {MenuActionKind::OpenedAbout, nullptr, nullptr, 0};
            case MenuRowKind::Info:
                return {};
            case MenuRowKind::Back:
                if (about_)
                {
                    about_ = false;
                    Rebuild(settings);
                    return {MenuActionKind::ReturnedToMain, nullptr, nullptr, 0};
                }
                // One level up (Q-09): option list to its section menu, section menu to the main menu
                nav_.Back();
                Rebuild(settings);
                if (nav_.Level() == MenuLevel::Section)
                {
                    return {MenuActionKind::ReturnedToSection, &CurrentSection(), nullptr, 0};
                }
                return {MenuActionKind::ReturnedToMain, nullptr, nullptr, 0};
            case MenuRowKind::Exit:
                return {MenuActionKind::Exit, nullptr, nullptr, 0};
        }
        return {};
    }

  private:
    const SettingSection &CurrentSection() const
    {
        return SETTINGS_MENU[nav_.Section()];
    }

    const SettingField &CurrentField() const
    {
        return CurrentSection().fields[nav_.Item()];
    }

    void Rebuild(const Settings &settings)
    {
        rows_.clear();
        selected_ = 0;
        if (about_)
        {
            title_ = text_.about;
            rows_.push_back({std::string("Version: ") + text_.version, MenuRowKind::Info, 0});
            rows_.push_back({std::string("Build: ") + text_.build, MenuRowKind::Info, 0});
            rows_.push_back({text_.back, MenuRowKind::Back, 0});
            return;
        }
        switch (nav_.Level())
        {
            case MenuLevel::Main:
                title_ = text_.title;
                for (size_t i = 0; i < SETTINGS_MENU_SECTIONS; ++i)
                {
                    rows_.push_back({SETTINGS_MENU[i].title, MenuRowKind::Section, i});
                }
                rows_.push_back({text_.about, MenuRowKind::About, 0});
                rows_.push_back({text_.exit, MenuRowKind::Exit, 0});
                break;
            case MenuLevel::Section:
            {
                const SettingSection &section = CurrentSection();
                title_ = section.title;
                for (size_t i = 0; i < section.field_count; ++i)
                {
                    const SettingField &field = section.fields[i];
                    const size_t current = field.get(settings);
                    const char *value = current < field.option_count ? field.option_labels[current] : "?";
                    rows_.push_back({std::string(field.label) + ": " + value, MenuRowKind::Setting, i});
                }
                rows_.push_back({text_.back, MenuRowKind::Back, 0});
                break;
            }
            case MenuLevel::Options:
            {
                const SettingField &field = CurrentField();
                const size_t current = field.get(settings);
                title_ = field.label;
                for (size_t i = 0; i < field.option_count; ++i)
                {
                    const char *prefix = i == current ? text_.selected_prefix : text_.unselected_prefix;
                    rows_.push_back({std::string(prefix) + field.option_labels[i], MenuRowKind::Option, i});
                }
                rows_.push_back({text_.back, MenuRowKind::Back, 0});
                break;
            }
        }
    }

    MenuText text_;
    MenuNavigator nav_;
    std::vector<MenuRow> rows_;
    std::string title_;
    size_t selected_ = 0;
    bool about_ = false;
};
} // namespace clarity::core
