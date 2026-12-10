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
    if (!screen_)
    {
        return;
    }

    // The entry on screen starts its expiry clock the first time it shows (Q-56). The view draws only when the log
    // or the entry changed
    const std::size_t top = log_.Top();
    if (top < log_.Count())
    {
        log_.MarkShown(log_.At(top).serial, now);
    }
    view_.Show(log_, top);
}

clarity::core::NavIntent ErrorPanel::OnButton(clarity::core::ButtonEvent event)
{
    if (event == clarity::core::ButtonEvent::Short)
    {
        return HandleShortPress();
    }
    if (event == clarity::core::ButtonEvent::Long)
    {
        return HandleLongPress();
    }
    return clarity::core::NavIntent::None;
}

clarity::core::NavIntent ErrorPanel::HandleShortPress()
{
    log_t(test_events::ERRORPANEL_SHORT_PRESS, log_.Count());

    const std::size_t index = log_.Top();
    if (index >= log_.Count())
    {
        log_w("ErrorPanel::HandleShortPress() - No errors to cycle through");
        return clarity::core::NavIntent::ClearErrors;
    }

    log_i("Removing viewed error: %s - %s", log_.At(index).source, log_.At(index).message);
    log_.RemoveSerial(log_.At(index).serial);

    if (!log_.HasActive())
    {
        // The last error was viewed
        return clarity::core::NavIntent::ClearErrors;
    }

    view_.Show(log_, log_.Top());
    return clarity::core::NavIntent::None;
}

clarity::core::NavIntent ErrorPanel::HandleLongPress()
{
    log_t(test_events::ERRORPANEL_LONG_PRESS);

    log_.Clear();

    // The screen manager restores: it shows a key or lock override that is still active, otherwise the user panel
    return clarity::core::NavIntent::ClearErrors;
}

} // namespace clarity
