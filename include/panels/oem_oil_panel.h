#pragma once

#include <cstdint>
#include <string>

#include "clarity/core/settings.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "ui/gauge.h"
#include "ui/panel.h"

namespace clarity
{

/**
 * @class OemOilPanel
 * @brief Main oil monitoring dashboard: a pressure gauge and a temperature gauge
 *
 * @details A long-lived Panel with two Gauge widgets drawn over each other, each on its own
 * 240 px scale so they show on either side of the screen. The panel does no sensing: the app hands it the latest
 * readings (SetReadings(), Q-21). Every Update() maps a reading to the gauge's scale units (unless that gauge's
 * needle is still moving) and hands it to the gauge, which applies the dead-band and the animation rules
 * (`clarity::core::GaugeMotion`).
 *
 * A theme change recolours the needles, icons and pivots in Update(); the shared styles follow by themselves.
 */
class OemOilPanel : public Panel
{
  public:
    OemOilPanel();

    static constexpr const char *NAME = panel_names::OIL;

    void Update(uint32_t now) override;

    /// The latest readings from the app; used by the next Update(). May be called while the panel is not shown
    void SetReadings(const clarity::core::OilReadings &readings)
    {
        readings_ = readings;
    }

    /// Takes a copy of the settings; the gauge dead-band is applied on the next pass (and in Build()), so it may
    /// be called while the panel is not shown
    void ApplySettings(const clarity::core::Settings &settings);

    /// Long press opens Config; short press does nothing
    clarity::core::NavIntent OnButton(clarity::core::ButtonEvent event) override;

  protected:
    void Build(lv_obj_t *screen, Theme &theme) override;
    void OnExit() override;

  private:
    static float PressureScaleValue(float bar);
    static float TemperatureScaleValue(float celsius);
    void ApplyGaugeSettings();

    clarity::core::Settings settings_{}; ///< Copy of the settings; applied by ApplyGaugeSettings()
    bool settings_dirty_ = true;
    Theme *theme_ = nullptr; ///< Valid between Build() and OnExit()

    clarity::core::OilReadings readings_{};
    Gauge pressure_gauge_;
    Gauge temperature_gauge_;

    clarity::core::ThemeId last_theme_ = clarity::core::ThemeId::Day; ///< Theme the gauges were coloured for
};

} // namespace clarity
