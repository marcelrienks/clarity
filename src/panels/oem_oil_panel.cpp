#include "panels/oem_oil_panel.h"

#include <math.h>
#include <variant>

#include "definitions/constants.h"
#include "ui/gauge_specs.h"
#include "utilities/logging.h"
#include "utilities/unit_converter.h"

namespace
{
int32_t ClampValue(int32_t value, int32_t min_val, int32_t max_val)
{
    if (value < min_val)
    {
        return min_val;
    }
    if (value > max_val)
    {
        return max_val;
    }
    return value;
}
} // namespace

OemOilPanel::OemOilPanel(clarity::hal::BoardIo &gpio, clarity::core::ErrorLog &errors)
    : pressure_sensor_(&gpio, errors), temperature_sensor_(&gpio, errors), pressure_gauge_(PRESSURE_GAUGE),
      temperature_gauge_(TEMPERATURE_GAUGE)
{
}

void OemOilPanel::Build(lv_obj_t *screen, Theme &theme)
{
    theme_ = &theme;

    pressure_sensor_.Init();
    temperature_sensor_.Init();
    settings_dirty_ = true;
    ApplySensorSettings();

    pressure_gauge_.Build(screen, theme);
    temperature_gauge_.Build(screen, theme);

    // Built with the applied theme's colours: Update() restyles only when it changes
    last_theme_ = theme.Active();
}

void OemOilPanel::OnExit()
{
    // The gauges' objects and animations are deleted with the screen
    theme_ = nullptr;
}

void OemOilPanel::Update(uint32_t now)
{
    (void)now;
    if (!screen_)
    {
        return;
    }

    // The shared styles follow a theme change by themselves (Theme::Apply()); the needle, icon and pivot
    // colours are set locally
    if (theme_->Active() != last_theme_)
    {
        last_theme_ = theme_->Active();
        pressure_gauge_.Restyle(theme_->Colors());
        temperature_gauge_.Restyle(theme_->Colors());
    }

    ApplySensorSettings();

    // A gauge that is still animating ignores readings, so skip reading its sensor
    if (!pressure_gauge_.Animating())
    {
        pressure_gauge_.AnimateTo(static_cast<float>(ReadPressure()));
    }
    if (!temperature_gauge_.Animating())
    {
        temperature_gauge_.AnimateTo(static_cast<float>(ReadTemperature()));
    }
}

clarity::core::NavIntent OemOilPanel::OnButton(clarity::core::ButtonEvent event)
{
    if (event != clarity::core::ButtonEvent::Long)
    {
        // No action on short press - monitoring panel
        log_v("OemOilPanel short press - no action");
        return clarity::core::NavIntent::None;
    }

    log_i("OemOilPanel long press - loading config panel");
    return clarity::core::NavIntent::OpenConfig;
}

// ========== Readings ==========

int32_t OemOilPanel::ReadPressure()
{
    return MapPressureValue(std::get<int32_t>(pressure_sensor_.GetReading()));
}

int32_t OemOilPanel::ReadTemperature()
{
    return MapTemperatureValue(std::get<int32_t>(temperature_sensor_.GetReading()));
}

/// Raw reading in the configured unit to the 0.1 bar display scale (0 to 60). The unit mapping moves out in
/// phase 8 (D-08, D-09)
int32_t OemOilPanel::MapPressureValue(int32_t sensor_value)
{
    // Convert to Bar if needed
    float bar_value = static_cast<float>(sensor_value);
    if (settings_.pressure.unit == clarity::core::PressureUnit::Psi)
    {
        bar_value = unit_converter::PsiToBar(bar_value);
    }
    else if (settings_.pressure.unit == clarity::core::PressureUnit::Kpa)
    {
        bar_value = unit_converter::KpaToBar(bar_value);
    }

    // Bar range (1 to 10) to the display scale (0 to 60)
    const int32_t bar = ClampValue(static_cast<int32_t>(bar_value), 1, sensor_constants::PRESSURE_MAX_BAR);
    return ((bar - 1) * 60) / (sensor_constants::PRESSURE_MAX_BAR - 1);
}

/// Raw reading in the configured unit to degrees Celsius, one to one on the display scale (0 to 120)
int32_t OemOilPanel::MapTemperatureValue(int32_t sensor_value)
{
    float celsius = static_cast<float>(sensor_value);
    if (settings_.temperature.unit == clarity::core::TemperatureUnit::Fahrenheit)
    {
        celsius = unit_converter::FahrenheitToCelsius(celsius);
    }

    return ClampValue(static_cast<int32_t>(celsius), sensor_constants::TEMPERATURE_MIN_CELSIUS,
                      sensor_constants::TEMPERATURE_MAX_CELSIUS);
}

// ========== Settings ==========

void OemOilPanel::ApplySettings(const clarity::core::Settings &settings)
{
    if (settings == settings_)
    {
        return;
    }
    settings_ = settings;
    settings_dirty_ = true;
}

/// Hands the settings to the sensors and gauges when they changed (D-05a to e): per-sensor unit, sample rate,
/// offset and scale, and the gauge dead-band
void OemOilPanel::ApplySensorSettings()
{
    if (!settings_dirty_)
    {
        return;
    }
    settings_dirty_ = false;

    const auto &p = settings_.pressure;
    const auto &t = settings_.temperature;

    pressure_sensor_.SetUpdateRate(p.sampleMs);
    pressure_sensor_.SetTargetUnit(clarity::core::ToString(p.unit));
    pressure_sensor_.SetCalibration(p.offset, p.scale);
    pressure_gauge_.SetDeadbandPercent(p.deadbandPct);

    temperature_sensor_.SetUpdateRate(t.sampleMs);
    temperature_sensor_.SetTargetUnit(clarity::core::ToString(t.unit));
    temperature_sensor_.SetCalibration(t.offset, t.scale);
    temperature_gauge_.SetDeadbandPercent(t.deadbandPct);

    log_t("Sensor settings updated - Pressure: %s %ums, Temp: %s %ums", clarity::core::ToString(p.unit), p.sampleMs,
          clarity::core::ToString(t.unit), t.sampleMs);
}
