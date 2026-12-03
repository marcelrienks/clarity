#include "panels/oem_oil_panel.h"

#include "definitions/constants.h"
#include "ui/gauge_specs.h"
#include "utilities/logging.h"

namespace clarity
{

OemOilPanel::OemOilPanel() : pressure_gauge_(PRESSURE_GAUGE), temperature_gauge_(TEMPERATURE_GAUGE)
{
}

void OemOilPanel::Build(lv_obj_t *screen, Theme &theme)
{
    theme_ = &theme;

    settings_dirty_ = true;
    ApplyGaugeSettings();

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

void OemOilPanel::Update(uint32_t /*now*/)
{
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

    ApplyGaugeSettings();

    // A gauge that is still animating ignores readings, so only hand it a value when it is idle
    if (!pressure_gauge_.Animating() && readings_.has_pressure)
    {
        pressure_gauge_.AnimateTo(PressureScaleValue(readings_.pressure_bar));
    }
    if (!temperature_gauge_.Animating() && readings_.has_temperature)
    {
        temperature_gauge_.AnimateTo(TemperatureScaleValue(readings_.temperature_c));
    }
}

clarity::core::NavIntent OemOilPanel::OnButton(clarity::core::ButtonEvent event)
{
    if (event != clarity::core::ButtonEvent::Long)
    {
        // No action on short press - monitoring panel
        return clarity::core::NavIntent::None;
    }

    log_i("OemOilPanel long press - loading config panel");
    return clarity::core::NavIntent::OpenConfig;
}

/// Bar to the gauge scale: 0.1 bar steps, held inside 0 to 6.0 bar (Q-01)
float OemOilPanel::PressureScaleValue(float bar)
{
    const float scaled = bar * 10.f;
    const float lo = static_cast<float>(sensor_constants::PRESSURE_DISPLAY_SCALE_MIN);
    const float hi = static_cast<float>(sensor_constants::PRESSURE_DISPLAY_SCALE_MAX);
    return scaled < lo ? lo : (scaled > hi ? hi : scaled);
}

/// Degrees Celsius to the gauge scale: one to one, held inside 0 to 120 C
float OemOilPanel::TemperatureScaleValue(float celsius)
{
    const float lo = static_cast<float>(sensor_constants::TEMPERATURE_DISPLAY_SCALE_MIN);
    const float hi = static_cast<float>(sensor_constants::TEMPERATURE_DISPLAY_SCALE_MAX);
    return celsius < lo ? lo : (celsius > hi ? hi : celsius);
}

void OemOilPanel::ApplySettings(const clarity::core::Settings &settings)
{
    if (settings == settings_)
    {
        return;
    }
    settings_ = settings;
    settings_dirty_ = true;
}

/// Hands the gauge dead-band to the gauges when the settings changed. Sample rate, offset and scale go to
/// OilSensors
void OemOilPanel::ApplyGaugeSettings()
{
    if (!settings_dirty_)
    {
        return;
    }
    settings_dirty_ = false;

    pressure_gauge_.SetDeadbandPercent(settings_.pressure.deadband_pct);
    temperature_gauge_.SetDeadbandPercent(settings_.temperature.deadband_pct);
}

} // namespace clarity
