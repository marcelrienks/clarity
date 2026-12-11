#pragma once

#include <cstddef>
#include <cstdint>

#include <lvgl.h>

#include "ui/theme.h"

namespace clarity
{

/**
 * @class ModeRing
 * @brief The ring at the edge of the display that shows a screen's mode (Q-44)
 *
 * @details A ring of SEGMENTS short 4 px lines at radius 116 to 120 px, created last so it is drawn on top of the
 * panel's other widgets. Hidden in view mode, solid in the theme's accent colour while the screen is active, grey for
 * 500 ms after a long press on a screen without actions. It takes no layout space and no input.
 *
 * Why segments and not one circle object: LVGL redraws the whole bounding box of an object whose style or visibility
 * changes, so one full-size ring redraws the entire display, gauges included, on every show and hide. That stalled
 * the Wokwi simulation. Each segment's box is small, so only the band at the edge is redrawn.
 *
 * The state (active, flashing, the 500 ms timing) and its `[T] Mode ring: ...` log lines run whether or not the
 * segments are drawn. The Wokwi test builds define CLARITY_TEST_NO_MODE_RING: the simulation renders LVGL far too
 * slowly to redraw with the ring in, so the scenarios prove the logic from the log lines and the drawing is checked by
 * eye (`debug-local` in the Wokwi IDE) and on the display (V-29).
 *
 * The objects belong to the panel's screen and are deleted with it; the panel calls Update() every pass to end the
 * flash.
 */
class ModeRing
{
  public:
    static constexpr uint32_t FLASH_MS = 500;
    static constexpr size_t SEGMENTS = 32;

    /// Creates the ring on screen (call last in Build()). Replaces any earlier pointer from a previous visit
    void Build(lv_obj_t *screen, const Palette &colors);

    /// Active: solid accent ring. View: hidden. Cancels a flash in progress
    void SetActive(bool active);

    /// Grey ring for FLASH_MS from now
    void Flash(uint32_t now);

    /// Ends the flash when its time is up
    void Update(uint32_t now);

    /// Recolours after a theme change
    void Restyle(const Palette &colors);

  private:
    void Show(lv_color_t colour);
    void Hide();

    bool entered_ = false; ///< Built for the current visit: the state below runs and logs
    bool drawn_ = false;   ///< The segments exist (false in the Wokwi builds, CLARITY_TEST_NO_MODE_RING)
    lv_obj_t *segment_[SEGMENTS] = {};
    lv_point_precise_t points_[SEGMENTS][2] = {}; ///< Per segment, relative to its own object; LVGL keeps the pointer
    lv_color_t accent_{};
    lv_color_t grey_{};
    bool active_ = false;
    bool flashing_ = false;
    uint32_t flash_start_ = 0;
};

} // namespace clarity
