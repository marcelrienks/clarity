#include "panels/error_panel.h"

#include "utilities/logging.h"

namespace clarity
{

ErrorPanel::ErrorPanel(clarity::core::ErrorLog &log) : log_(log)
{
}

void ErrorPanel::Build(lv_obj_t *screen, Theme &theme)
{
    log_i("Error panel activated - switching to error display mode");

    view_.Build(screen, theme.Colors());
    view_.Show(log_, log_.Top());
}

void ErrorPanel::Update(uint32_t now)
{
    (void)now;
    if (!screen_)
    {
        return;
    }

    // The view draws only when the log or the entry changed
    view_.Show(log_, log_.Top());
}

} // namespace clarity
