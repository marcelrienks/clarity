#pragma once

#include <lvgl.h>

#include "ui/panel.h"
#include "ui/theme.h"

namespace clarity
{

/// Bottom offset of the hint on every notification panel, so it sits in the same place on all of them
inline constexpr int NOTIFICATION_HINT_OFFSET_Y = -16;

/// Draws the hint of a notification panel (what the two presses do) at the bottom of `parent`, in Montserrat 12.
/// `text` must outlive the label (a string literal)
lv_obj_t *BuildNotificationHint(lv_obj_t *parent, const char *text, const Palette &palette);

/**
 * @class NotificationPanel
 * @brief Base for what the system puts over the screens: the Key, Lock and Error panels
 *
 * @details A notification panel has no mode and takes no presses: the navigator turns a short press into a dismiss
 * and a long press into dismiss all (Q-46). The base gives every one the same hint in the same place.
 */
class NotificationPanel : public Panel
{
  protected:
    /// Adds the hint to the panel's screen
    void BuildHint(lv_obj_t *screen, const char *text, const Palette &palette) const
    {
        BuildNotificationHint(screen, text, palette);
    }
};

} // namespace clarity
