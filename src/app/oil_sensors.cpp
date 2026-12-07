#include "app/oil_sensors.h"

#include "utilities/logging.h"

namespace clarity
{

OilSensors::OilSensors(clarity::hal::BoardIo &board_io, clarity::core::ErrorLog &errors)
    : pressure_(board_io, errors), temperature_(board_io, errors)
{
}

void OilSensors::Update(uint32_t now)
{
    // The channels average samples over their window, so both are sampled on every pass
    pressure_.Update(now);
    temperature_.Update(now);
}

void OilSensors::ApplySettings(const clarity::core::Settings &settings)
{
    if (has_applied_ && settings == applied_)
    {
        return;
    }
    applied_ = settings;
    has_applied_ = true;

    const auto &p = settings.pressure;
    const auto &t = settings.temperature;
    pressure_.SetUpdateRate(p.sample_ms);
    pressure_.SetCalibration(p.offset, p.scale);
    temperature_.SetUpdateRate(t.sample_ms);
    temperature_.SetCalibration(t.offset, t.scale);

    log_t(test_events::SENSOR_SETTINGS_APPLIED, clarity::core::ToString(p.unit), p.sample_ms,
          clarity::core::ToString(t.unit), t.sample_ms);
}

clarity::core::OilReadings OilSensors::Readings() const
{
    clarity::core::OilReadings r;
    r.has_pressure = pressure_.HasValue();
    r.pressure_bar = pressure_.Bar();
    r.has_temperature = temperature_.HasValue();
    r.temperature_c = temperature_.Celsius();
    return r;
}

} // namespace clarity
