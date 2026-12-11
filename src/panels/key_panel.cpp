#include "panels/key_panel.h"

#include <icons/key_solid.h>

#include "utilities/logging.h"

namespace clarity
{

void KeyPanel::SetState(clarity::core::KeyState state)
{
    state_ = state;
    if (screen_)
    {
        ApplyColor();
    }
}

void KeyPanel::Build(lv_obj_t *screen, Theme &theme)
{
    theme_ = &theme;
    icon_.Build(screen, &key_solid);
    ApplyColor();
    BuildHint(screen, ui_strings::hint_text::KEY_LOCK_NOTIFICATION, theme.Colors());
}

void KeyPanel::OnExit()
{
    theme_ = nullptr;
}

void KeyPanel::ApplyColor()
{
    // Inactive is treated as not present
    if (state_ == clarity::core::KeyState::Present)
    {
        icon_.SetColor(theme_->Colors().key_present);
        log_t(test_events::KEY_ICON_GREEN);
    }
    else
    {
        icon_.SetColor(theme_->Colors().key_not_present);
        log_t(test_events::KEY_ICON_RED);
    }
}

} // namespace clarity
