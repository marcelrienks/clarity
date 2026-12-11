#pragma once

#include <cstddef>
#include <cstdint>

namespace clarity::core
{
/// Where the Config menu is: the main menu (sections), a section menu (its settings) or a setting's option list.
enum class MenuLevel : uint8_t
{
    Main,
    Section,
    Options
};

/// Menu-level navigation for the Config panel, with no LVGL. The static menu table (Q-14) supplies the
/// section and item counts; the panel only draws what this reports.
///
/// Back rule (Q-09): from an option list go to its section menu; from a section menu go to the main menu.
/// The main menu has no Back row: it ends with Exit, which is a separate action (MenuActionKind::Exit, answered by
/// Deactivate).
class MenuNavigator
{
  public:
    constexpr MenuLevel Level() const noexcept
    {
        return level_;
    }

    /// Section being viewed. Meaningful at the Section and Options levels.
    constexpr size_t Section() const noexcept
    {
        return section_;
    }

    /// Setting whose option list is open. Meaningful at the Options level.
    constexpr size_t Item() const noexcept
    {
        return item_;
    }

    /// Main -> Section. Ignored from any other level.
    constexpr bool EnterSection(size_t section) noexcept
    {
        if (level_ != MenuLevel::Main)
        {
            return false;
        }
        section_ = section;
        level_ = MenuLevel::Section;
        return true;
    }

    /// Section -> Options. Ignored from any other level.
    constexpr bool OpenOptions(size_t item) noexcept
    {
        if (level_ != MenuLevel::Section)
        {
            return false;
        }
        item_ = item;
        level_ = MenuLevel::Options;
        return true;
    }

    /// Goes up one level. Returns false (and stays put) at the main menu.
    constexpr bool Back() noexcept
    {
        switch (level_)
        {
            case MenuLevel::Options:
                level_ = MenuLevel::Section;
                return true;
            case MenuLevel::Section:
                level_ = MenuLevel::Main;
                return true;
            case MenuLevel::Main:
                break;
        }
        return false;
    }

    /// Back to the main menu, as when the panel is entered.
    constexpr void Reset() noexcept
    {
        level_ = MenuLevel::Main;
        section_ = 0;
        item_ = 0;
    }

  private:
    MenuLevel level_ = MenuLevel::Main;
    size_t section_ = 0;
    size_t item_ = 0;
};
} // namespace clarity::core
