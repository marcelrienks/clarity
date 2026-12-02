#include "sensors/oil_temperature_sensor.h"

#include <cmath>

#include "utilities/logging.h"

namespace clarity
{

OilTemperatureSensor::OilTemperatureSensor(clarity::hal::BoardIo &board_io, clarity::core::ErrorLog &errors,
                                           uint32_t sample_ms)
    : board_io_(board_io), errors_(errors), channel_(SENDER, sample_ms, LIMITS)
{
}

void OilTemperatureSensor::Update(uint32_t now)
{
    channel_.Sample(now, board_io_.AnalogReadMilliVolts(clarity::hal::board::PIN_OIL_TEMPERATURE));
    if (!channel_.Updated())
    {
        return;
    }
    if (!channel_.Plausible())
    {
        if (!fault_reported_)
        {
            fault_reported_ = true;
            errors_.Report(now, clarity::core::ErrorLevel::Warning, clarity::core::Fault::SensorImplausible,
                           "Temperature sensor", "Open or shorted sender (%.0f mV)",
                           static_cast<double>(channel_.LastMillivolts()));
        }
        return;
    }
    fault_reported_ = false;
    if (!channel_.HasValue())
    {
        return;
    }

    // Log when the displayed value (whole degrees) changes
    const int32_t degrees = static_cast<int32_t>(std::lround(channel_.Value()));
    if (degrees != last_degrees_)
    {
        last_degrees_ = degrees;
        log_t(test_events::TEMPERATURE_READING_C, static_cast<int>(degrees));
    }
}

void OilTemperatureSensor::SetUpdateRate(uint32_t sample_ms)
{
    channel_.SetSampleMs(sample_ms);
}

void OilTemperatureSensor::SetCalibration(float offset, float scale)
{
    channel_.SetCalibration({offset, scale});
}

} // namespace clarity
