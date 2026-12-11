#pragma once

#include <cstddef>
#include <cstdint>

#include "clarity/core/error_log.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/error_view.h"
#include "ui/notification_panel.h"

namespace clarity
{

/**
 * @class ErrorPanel
 * @brief Shows the top error of the log: the notification for the error log entries
 *
 * @details A long-lived Panel over one ErrorView. It reads the application's ErrorLog directly (no copy):
 * Update() shows ErrorLog::Top() (most severe, then oldest), and the view redraws only when the log's revision
 * or that entry changed. The screen manager marks the entry shown, which starts its expiry (Q-56).
 *
 * The panel takes no presses. A short press removes the shown entry at any level (Q-57) and a long press clears
 * the log and dismisses every notification; both are the navigator's (Q-46).
 */
class ErrorPanel : public NotificationPanel
{
  public:
    explicit ErrorPanel(clarity::core::ErrorLog &log);

    static constexpr const char *NAME = panel_names::ERROR;

    void Update(uint32_t now) override;

  protected:
    void Build(lv_obj_t *screen, Theme &theme) override;

  private:
    clarity::core::ErrorLog &log_;
    ErrorView view_;
};

} // namespace clarity
