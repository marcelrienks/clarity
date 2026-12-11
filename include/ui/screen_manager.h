#pragma once

#include <cstdint>

#include "app/inputs.h"
#include "app/settings_service.h"
#include "clarity/core/navigator.h"
#include "clarity/core/settings.h"
#include "clarity/core/types.h"
#include "panels/config_panel.h"
#include "panels/error_panel.h"
#include "panels/key_panel.h"
#include "panels/lock_panel.h"
#include "panels/oem_oil_panel.h"
#include "panels/splash_panel.h"
#include "ui/screen_panel.h"

namespace clarity
{

class SettingsService;
class Panel;
class Theme;

/**
 * @class ScreenManager
 * @brief The single owner of the screen: performs every panel transition
 *
 * @details Nothing else changes the active screen. The loop calls Apply() once per pass with the notification
 * conditions and the press. The decisions (the notification shown, the current screen and its mode, what a press
 * does, the press cancel, the splash, the lights theme) are made by `clarity::core::Navigator`, which is
 * host-tested; read its class comment for the rules. This class holds what needs LVGL: the panels, the `Load()`
 * calls, the swap order and the `[T]` log lines for the navigator's events. At most one transition is applied per
 * pass, outside any panel or LVGL callback. Panels never call back: an active screen answers a press with
 * Stay or Deactivate, and the splash reports Finished().
 *
 * The panels are long-lived members: Enter() builds a panel's LVGL tree and Exit() deletes it, so a panel keeps its
 * state between visits only where it chooses to. The previous panel is exited only once the next screen is loaded
 * (swap order). A reload of the panel already shown (key state change) recolours the key panel in place and does
 * nothing for the others.
 */
class ScreenManager
{
  public:
    ScreenManager(clarity::core::ErrorLog &errors, Theme &theme, SettingsService &settings);
    ScreenManager(const ScreenManager &) = delete;
    ScreenManager &operator=(const ScreenManager &) = delete;
    ~ScreenManager();

    /// Shows the first panel from the seeded inputs: a key or lock notification directly, with no splash,
    /// otherwise the first screen, behind the splash when the Show Splash setting is on
    void Begin(const clarity::core::VehicleInputs &vehicle);

    /// The single transition point: call once per loop pass. `press` is the completed press of this pass, if any.
    /// Cancels the press in progress through `inputs` when what is shown changed without it (Q-52, Q-58)
    void Apply(uint32_t now, const clarity::core::VehicleInputs &vehicle, clarity::core::ButtonEvent button,
               Inputs &inputs);

    /// Hands the latest oil readings to the oil panel, then calls the current panel's Update(now). Every loop pass
    void Update(uint32_t now, const clarity::core::OilReadings &readings);

    /// Hands a copy of the settings to the panels that use them (the oil panel gauges, the splash); call whenever they
    /// change
    void ApplySettings(const clarity::core::Settings &settings);

    /// The panel on screen (Splash before Begin())
    clarity::core::PanelId Current() const noexcept
    {
        return navigator_.Current();
    }

  private:
    void Execute(const clarity::core::NavStep &step, uint32_t now);
    void Handle(const clarity::core::NavEvent &event, uint32_t now);
    void Load(clarity::core::PanelId panel, clarity::core::KeyState key, clarity::core::ScreenMode mode);
    Panel &PanelFor(clarity::core::PanelId panel);
    ScreenPanel *ShownScreen();
    bool PanelFinished() const;

    clarity::core::ErrorLog &errors_;
    Theme &theme_;
    SettingsService &settings_;

    clarity::core::Navigator navigator_;
    SplashPanel splash_;
    KeyPanel key_;
    LockPanel lock_;
    OemOilPanel oil_;
    ConfigPanel config_;
    ErrorPanel error_;
    Panel *active_ = nullptr; ///< The panel on screen; nullptr before Begin()
};

} // namespace clarity
