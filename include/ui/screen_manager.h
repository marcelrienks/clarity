#pragma once

#include <cstdint>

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

namespace clarity
{

class SettingsService;
class Panel;
class Theme;

/**
 * @class ScreenManager
 * @brief The single owner of the screen: performs every panel transition
 *
 * @details Nothing else changes the active screen. The loop hands it the button event (OnButton()) and then the
 * sampled inputs once per pass (Apply()). The decisions (override priority, splash deferral, error-panel tracking,
 * restoration, Config as a modal over the user panel, the lights theme) are made by `clarity::core::Navigator`,
 * which is host-tested; read its class comment for the rules. This class holds what needs LVGL: the panels, the
 * `Load()` calls, the swap order and the `[T]` log lines for the navigator's events. At most one transition is
 * applied per pass, outside any panel or LVGL callback. Panels never call back: a button press returns a
 * NavIntent for the navigator, and the splash reports Finished().
 *
 * The six panels are long-lived members: Enter() builds a panel's LVGL tree and Exit() deletes it, so a panel keeps
 * its state between visits only where it chooses to. The previous panel is exited only once the next screen is
 * loaded (swap order). A reload of the panel already shown (key state change, a remaining override
 * re-activated) recolours the key panel in place and does nothing for the others.
 */
class ScreenManager
{
  public:
    ScreenManager(clarity::core::ErrorLog &errors, Theme &theme, SettingsService &settings);
    ScreenManager(const ScreenManager &) = delete;
    ScreenManager &operator=(const ScreenManager &) = delete;
    ~ScreenManager();

    /// Shows the first panel from the seeded inputs: a key or lock override directly, with no splash and no
    /// default panel, otherwise the default panel, behind the splash when the Show Splash setting is on
    void Begin(const clarity::core::VehicleInputs &vehicle);

    /// Hands a completed press to the current panel and keeps the intent it returns for the next Apply()
    void OnButton(clarity::core::ButtonEvent event);

    /// The single transition point: call once per loop pass, after OnButton()
    void Apply(const clarity::core::VehicleInputs &vehicle, bool errors_active);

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
    void Execute(const clarity::core::NavStep &step);
    void Handle(const clarity::core::NavEvent &event);
    void Load(clarity::core::PanelId panel, clarity::core::KeyState key);
    Panel &PanelFor(clarity::core::PanelId panel);
    bool PanelFinished() const;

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
