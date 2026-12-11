#include "ui/notification_panel.h"

namespace clarity
{

lv_obj_t *BuildNotificationHint(lv_obj_t *parent, const char *text, const Palette &palette)
{
    lv_obj_t *hint = lv_label_create(parent);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(hint, palette.menu_hint, 0);
    lv_label_set_text_static(hint, text);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, NOTIFICATION_HINT_OFFSET_Y);
    return hint;
}

} // namespace clarity
