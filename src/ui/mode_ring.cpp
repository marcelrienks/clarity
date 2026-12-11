#include "ui/mode_ring.h"

#include <algorithm>
#include <cmath>

#include "definitions/constants.h"
#include "utilities/logging.h"

namespace clarity
{

namespace
{
constexpr float CENTRE = 120.f;      ///< Display centre, x and y
constexpr float RADIUS = 118.f;      ///< Centre line of the ring: 116 to 120 px with a 4 px line
constexpr int32_t LINE_WIDTH = 4;
constexpr int32_t MARGIN = 3;        ///< Room around a segment's points for its width and round ends
constexpr float PI = 3.14159265f;
} // namespace

void ModeRing::Build(lv_obj_t *screen, const Palette &colors)
{
    active_ = false;
    flashing_ = false;
    accent_ = colors.menu_selected_item;
    grey_ = colors.menu_hint;

    entered_ = true;
    drawn_ = false;
#ifdef CLARITY_TEST_NO_MODE_RING
    // No segments: see the class comment. The state and its logs still run
    return;
#endif
    for (size_t i = 0; i < SEGMENTS; ++i)
    {
        // Chord from angle i to i + 1; the segments meet at their ends, round caps close the joints
        const float a0 = 2.f * PI * static_cast<float>(i) / static_cast<float>(SEGMENTS);
        const float a1 = 2.f * PI * static_cast<float>(i + 1) / static_cast<float>(SEGMENTS);
        const float x0 = CENTRE + RADIUS * std::sin(a0);
        const float y0 = CENTRE - RADIUS * std::cos(a0);
        const float x1 = CENTRE + RADIUS * std::sin(a1);
        const float y1 = CENTRE - RADIUS * std::cos(a1);

        const int32_t left = static_cast<int32_t>(std::min(x0, x1)) - MARGIN;
        const int32_t top = static_cast<int32_t>(std::min(y0, y1)) - MARGIN;
        points_[i][0] = {static_cast<lv_value_precise_t>(x0 - static_cast<float>(left)),
                         static_cast<lv_value_precise_t>(y0 - static_cast<float>(top))};
        points_[i][1] = {static_cast<lv_value_precise_t>(x1 - static_cast<float>(left)),
                         static_cast<lv_value_precise_t>(y1 - static_cast<float>(top))};

        lv_obj_t *line = lv_line_create(screen);
        lv_line_set_points(line, points_[i], 2);
        lv_obj_set_pos(line, left, top);
        lv_obj_set_style_line_width(line, LINE_WIDTH, 0);
        lv_obj_set_style_line_rounded(line, true, 0);
        lv_obj_set_style_line_color(line, accent_, 0);
        lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
        segment_[i] = line;
    }
    drawn_ = true;
}

void ModeRing::SetActive(bool active)
{
    if (entered_ && active != active_)
    {
        if (active)
        {
            log_t(test_events::MODE_RING_ACTIVE);
        }
        else
        {
            log_t(test_events::MODE_RING_OFF);
        }
    }
    active_ = active;
    flashing_ = false;
    if (active)
    {
        Show(accent_);
    }
    else
    {
        Hide();
    }
}

void ModeRing::Flash(uint32_t now)
{
    if (!entered_ || active_)
    {
        return;
    }
    log_t(test_events::MODE_RING_FLASH);
    flashing_ = true;
    flash_start_ = now;
    Show(grey_);
}

void ModeRing::Update(uint32_t now)
{
    if (flashing_ && now - flash_start_ >= FLASH_MS)
    {
        flashing_ = false;
        log_t(test_events::MODE_RING_FLASH_ENDED);
        Hide();
    }
}

void ModeRing::Restyle(const Palette &colors)
{
    accent_ = colors.menu_selected_item;
    grey_ = colors.menu_hint;
    if (drawn_ && (active_ || flashing_))
    {
        Show(active_ ? accent_ : grey_);
    }
}

void ModeRing::Show(lv_color_t colour)
{
    if (!drawn_)
    {
        return;
    }
    for (lv_obj_t *line : segment_)
    {
        lv_obj_set_style_line_color(line, colour, 0);
        lv_obj_clear_flag(line, LV_OBJ_FLAG_HIDDEN);
    }
}

void ModeRing::Hide()
{
    if (!drawn_)
    {
        return;
    }
    for (lv_obj_t *line : segment_)
    {
        lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
    }
}

} // namespace clarity
