#include "ui/theme.h"

#include "utilities/logging.h"

namespace clarity
{

namespace
{
using clarity::core::ThemeId;

// Day: dark grey background, light grey accents
constexpr Palette DAY_PALETTE{
    .background = ColorHex(0x121212),
    .text = ColorHex(0xEEEEEE),
    .gauge_normal = ColorHex(0xEEEEEE),
    .gauge_danger = ColorHex(0xB00020),
    .gauge_ticks = ColorHex(0xF0F0E8),
    .needle_normal = ColorHex(0xFFFFFF),
    .needle_danger = ColorHex(0xDC143C),
    .needle_highlight = ColorHex(0xFFFFFF),
    .pivot_center = ColorHex(0x505050),
    .pivot_edge = ColorHex(0x2A2A2A),
    .pivot_border = ColorHex(0x1A1A1A),
    .pivot_shadow = ColorHex(0x000000),
    .pivot_highlight = ColorHex(0x707070),
    .pivot_visible = true,
    .key_present = ColorHex(0x006400),
    .key_not_present = ColorHex(0xDC143C),
    .lock_engaged = ColorHex(0xDC143C),
    .menu_background = ColorHex(0x121212), // The screen background
    .menu_title = ColorHex(0xCCCCCC),
    .menu_hint = ColorHex(0x888888),
    .menu_item = ColorHex(0xEEEEEE),
    .menu_selected_item = ColorHex(0xFFFFFF),
    .menu_selected_background = ColorHex(0x555555),
    .menu_selected_border = ColorHex(0x888888),
    .error_critical = ColorHex(0xFF0000),
    .error_error = ColorHex(0xFFFF00),
    .error_warning = ColorHex(0xFFFFFF),
};

// Night: black background with red accents to match the dash lighting. The danger colour is the normal one,
// so the gauge icons stay red, and the pivot blends into the background
constexpr Palette NIGHT_PALETTE{
    .background = ColorHex(0x000000),
    .text = ColorHex(0xB00020),
    .gauge_normal = ColorHex(0xB00020),
    .gauge_danger = ColorHex(0xB00020),
    .gauge_ticks = ColorHex(0xB00020),
    .needle_normal = ColorHex(0xFFFFFF),
    .needle_danger = ColorHex(0xDC143C),
    .needle_highlight = ColorHex(0xFFFFFF),
    .pivot_center = ColorHex(0x505050),
    .pivot_edge = ColorHex(0x2A2A2A),
    .pivot_border = ColorHex(0x1A1A1A),
    .pivot_shadow = ColorHex(0x000000),
    .pivot_highlight = ColorHex(0x707070),
    .pivot_visible = false,
    .key_present = ColorHex(0x006400),
    .key_not_present = ColorHex(0xDC143C),
    .lock_engaged = ColorHex(0xDC143C),
    .menu_background = ColorHex(0x1A0000),
    .menu_title = ColorHex(0xFF6666),
    .menu_hint = ColorHex(0x993333),
    .menu_item = ColorHex(0xB00020),
    .menu_selected_item = ColorHex(0xFF0000),
    .menu_selected_background = ColorHex(0x4D1F1F),
    .menu_selected_border = ColorHex(0x993333),
    .error_critical = ColorHex(0xFF0000),
    .error_error = ColorHex(0xFFFF00),
    .error_warning = ColorHex(0xFFFFFF),
};

// Error: high contrast while the error panel is shown. The gauge, key and menu roles are never on screen with
// it; they keep the Day values
constexpr Palette ERROR_PALETTE{
    .background = ColorHex(0x000000),
    .text = ColorHex(0xFFFFFF),
    .gauge_normal = ColorHex(0xFFFFFF),
    .gauge_danger = ColorHex(0xFF0000),
    .gauge_ticks = ColorHex(0xFFFFFF),
    .needle_normal = ColorHex(0xFFFFFF),
    .needle_danger = ColorHex(0xFF0000),
    .needle_highlight = ColorHex(0xFFFFFF),
    .pivot_center = ColorHex(0x505050),
    .pivot_edge = ColorHex(0x2A2A2A),
    .pivot_border = ColorHex(0x1A1A1A),
    .pivot_shadow = ColorHex(0x000000),
    .pivot_highlight = ColorHex(0x707070),
    .pivot_visible = true,
    .key_present = ColorHex(0xFFFFFF),
    .key_not_present = ColorHex(0xFFFFFF),
    .lock_engaged = ColorHex(0xFF0000),
    .menu_background = ColorHex(0x000000), // The screen background
    .menu_title = ColorHex(0xCCCCCC),
    .menu_hint = ColorHex(0x888888),
    .menu_item = ColorHex(0xEEEEEE),
    .menu_selected_item = ColorHex(0xFFFFFF),
    .menu_selected_background = ColorHex(0x555555),
    .menu_selected_border = ColorHex(0x888888),
    .error_critical = ColorHex(0xFF0000),
    .error_error = ColorHex(0xFFFF00),
    .error_warning = ColorHex(0xFFFFFF),
};

} // namespace

const Palette &PaletteFor(ThemeId id)
{
    switch (id)
    {
        case ThemeId::Night:
            return NIGHT_PALETTE;
        case ThemeId::Error:
            return ERROR_PALETTE;
        case ThemeId::Day:
            break;
    }
    return DAY_PALETTE;
}

Theme::~Theme()
{
    if (!initialized_)
    {
        return;
    }
    lv_style_reset(&background_style_);
    lv_style_reset(&text_style_);
    lv_style_reset(&gauge_main_style_);
    lv_style_reset(&gauge_indicator_style_);
    lv_style_reset(&gauge_items_style_);
    lv_style_reset(&gauge_danger_section_style_);
}

void Theme::Init()
{
    if (initialized_)
    {
        return;
    }

    lv_style_init(&background_style_);
    lv_style_init(&text_style_);
    lv_style_init(&gauge_main_style_);
    lv_style_init(&gauge_indicator_style_);
    lv_style_init(&gauge_items_style_);
    lv_style_init(&gauge_danger_section_style_);

    // Theme-independent properties
    lv_style_set_bg_opa(&background_style_, LV_OPA_COVER);
    lv_style_set_text_opa(&text_style_, LV_OPA_COVER);
    lv_style_set_arc_width(&gauge_main_style_, 0);
    lv_style_set_length(&gauge_indicator_style_, 25);
    lv_style_set_line_width(&gauge_indicator_style_, 7);
    lv_style_set_length(&gauge_items_style_, 18);
    lv_style_set_line_width(&gauge_items_style_, 2);
    lv_style_set_line_width(&gauge_danger_section_style_, 5);

    initialized_ = true;
    active_ = ThemeId::Day;
    SetStyles(DAY_PALETTE);
    log_t(test_events::THEME_APPLIED, clarity::core::ToString(active_));
}

bool Theme::Apply(ThemeId id)
{
    if (!initialized_ || id == active_)
    {
        return false;
    }

    active_ = id;
    SetStyles(PaletteFor(id));
    log_t(test_events::THEME_APPLIED, clarity::core::ToString(id));

    // Refresh every object that uses a shared style, on every screen
    lv_obj_report_style_change(nullptr);
    return true;
}

void Theme::SetStyles(const Palette &palette)
{
    lv_style_set_bg_color(&background_style_, palette.background);
    lv_style_set_text_color(&text_style_, palette.text);
    lv_style_set_line_color(&gauge_indicator_style_, palette.gauge_ticks);
    lv_style_set_line_color(&gauge_items_style_, palette.gauge_ticks);
    lv_style_set_line_color(&gauge_danger_section_style_, palette.gauge_danger);
}

} // namespace clarity
