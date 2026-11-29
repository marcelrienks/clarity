#pragma once

#include <cstdint>
#include <string>

#include "clarity/core/error_log.h"
#include "clarity/core/settings.h"
#include "clarity/core/types.h"
#include "definitions/constants.h"
#include "hal/board_io.h"
#include "sensors/oil_pressure_sensor.h"
#include "sensors/oil_temperature_sensor.h"
#include "ui/gauge.h"
#include "ui/panel.h"

/**
 * @class OemOilPanel
 * @brief Main oil monitoring dashboard: a pressure gauge and a temperature gauge
 *
 * @details A long-lived Panel (A-05) with two Gauge widgets (A-09) drawn over each other, each on its own
 * 240 px scale so they show on either side of the screen. The panel owns the two oil sensors until phase 8
 * moves sensing out: every Update() reads each sensor (unless that gauge's needle is still moving), maps the
 * reading to the gauge's scale units and hands it to the gauge, which applies the dead-band and the animation
 * rules (`clarity::core::GaugeMotion`).
 *
 * A theme change recolours the needles, icons and pivots in Update(); the shared styles follow by themselves.
 */
class OemOilPanel : public Panel
{
  public:
    OemOilPanel(clarity::hal::BoardIo &gpio, clarity::core::ErrorLog &errors);

    static constexpr const char *NAME = panel_names::OIL;

    void Update(uint32_t now) override;

    /// Takes a copy of the settings: units, per-sensor sample rate, offset and scale, and gauge dead-band.
    /// Applied on the next pass (and in Build()), so it may be called while the panel is not shown
    void ApplySettings(const clarity::core::Settings &settings);

    /// Long press opens Config; short press does nothing
    clarity::core::NavIntent OnButton(clarity::core::ButtonEvent event) override;

  protected:
    void Build(lv_obj_t *screen, Theme &theme) override;
    void OnExit() override;

  private:

    int32_t ReadPressure();
    int32_t ReadTemperature();
    int32_t MapPressureValue(int32_t sensor_value);
    int32_t MapTemperatureValue(int32_t sensor_value);
    void ApplySensorSettings();

    clarity::core::Settings settings_{}; ///< Copy of the settings; applied by ApplySensorSettings()
    bool settings_dirty_ = true;
    Theme *theme_ = nullptr; ///< Valid between Build() and OnExit()

    OilPressureSensor pressure_sensor_;
    OilTemperatureSensor temperature_sensor_;
    Gauge pressure_gauge_;
    Gauge temperature_gauge_;

    clarity::core::ThemeId last_theme_ = clarity::core::ThemeId::Day; ///< Theme the gauges were coloured for
};
