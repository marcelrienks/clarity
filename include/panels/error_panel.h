#pragma once

#include <cstddef>
#include <cstdint>

#include "clarity/core/error_log.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/error_view.h"
#include "ui/panel.h"

namespace clarity
{

/**
 * @class ErrorPanel
 * @brief Shows the pending errors one at a time, most severe first
 *
 * @details A long-lived Panel over one ErrorView. It reads the application's ErrorLog directly (no copy):
 * Update() shows ErrorLog::Top() (most severe, then oldest), marks it shown so its expiry starts, and the
 * view redraws only when the log's revision or that entry changed.
 *
 * A short press removes the shown error from the log at any level (Q-57) and shows the next one. Removing the
 * last one returns ClearErrors; a long press clears everything at once. The
 * screen manager then restores the panel that was shown before.
 */
class ErrorPanel : public Panel
{
  public:
    explicit ErrorPanel(clarity::core::ErrorLog &log);

    static constexpr const char *NAME = panel_names::ERROR;

    void Update(uint32_t now) override;

    clarity::core::NavIntent OnButton(clarity::core::ButtonEvent event) override;

  protected:
    void Build(lv_obj_t *screen, Theme &theme) override;

  private:
    clarity::core::NavIntent HandleShortPress();
    clarity::core::NavIntent HandleLongPress();

    clarity::core::ErrorLog &log_;
    ErrorView view_;
};

} // namespace clarity
