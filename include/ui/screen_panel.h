#pragma once

#include <cstdint>

#include "clarity/core/navigator.h"
#include "ui/panel.h"

namespace clarity
{

/**
 * @class ScreenPanel
 * @brief Base for the user's screens (Oil, Config, later the others): a view mode and, for some, an active mode
 *
 * @details A screen is in view mode when it is shown. A long press on a screen with actions makes it active; the
 * navigator then hands every press to OnActiveButton() until the panel answers Deactivate or a notification takes
 * over (OnDeactivated()). A mode change does not reload the panel: the screen manager calls SetMode(), which
 * calls OnModeChanged() when the panel is entered. A panel that has an active mode builds both layers in Build()
 * and shows the one for the mode, so only Exit() deletes anything (the Panel rules).
 */
class ScreenPanel : public Panel
{
  public:
    /// Sets the mode. Called before Enter() and on every mode change; OnModeChanged() runs only while entered
    void SetMode(clarity::core::ScreenMode mode)
    {
        if (mode == mode_)
        {
            return;
        }
        mode_ = mode;
        if (screen_)
        {
            OnModeChanged(mode);
        }
    }

    clarity::core::ScreenMode Mode() const noexcept
    {
        return mode_;
    }

    /// A long press on a screen without actions. The mode ring flash arrives with the ring widget (V-05)
    virtual void FlashNoActions(uint32_t now)
    {
        (void)now;
    }

    /// A press handed over while the screen is active. Only screens with actions are ever active
    virtual clarity::core::ScreenAnswer OnActiveButton(const clarity::core::Press &press, uint32_t now)
    {
        (void)press;
        (void)now;
        return clarity::core::ScreenAnswer::Stay;
    }

    /// A notification took over while the screen was active (Q-53): stop what is running. The panel is replaced
    /// right after, so leave the layers as they are
    virtual void OnDeactivated(uint32_t now)
    {
        (void)now;
    }

  protected:
    /// Show or hide the layer for the mode. Also call it at the end of Build()
    virtual void OnModeChanged(clarity::core::ScreenMode mode)
    {
        (void)mode;
    }

  private:
    clarity::core::ScreenMode mode_ = clarity::core::ScreenMode::View;
};

} // namespace clarity
