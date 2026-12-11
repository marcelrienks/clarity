#include "panels/lock_panel.h"

#include <icons/lock_alt_solid.h>

namespace clarity
{

void LockPanel::Build(lv_obj_t *screen, Theme &theme)
{
    icon_.Build(screen, &lock_alt_solid);
    icon_.SetColor(theme.Colors().lock_engaged);
    BuildHint(screen, ui_strings::hint_text::KEY_LOCK_NOTIFICATION, theme.Colors());
}

} // namespace clarity
