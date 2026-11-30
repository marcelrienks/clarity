#include "sensors/oil_pressure_sensor.h"

#include <cmath>

#include "utilities/logging.h"

OilPressureSensor::OilPressureSensor(clarity::hal::BoardIo &board_io, uint32_t sample_ms)
    : board_io_(board_io), channel_(SENDER, sample_ms)
{
}

void OilPressureSensor::Update(uint32_t now)
{
    channel_.Sample(now, board_io_.AnalogReadMilliVolts(clarity::hal::board::PIN_OIL_PRESSURE));
    if (!channel_.Updated() || !channel_.HasValue())
    {
        return;
    }

    // Log when the displayed value (0.1 bar) changes
    const int32_t tenths = static_cast<int32_t>(std::lround(channel_.Value() * 10.f));
    if (tenths != last_tenths_)
    {
        last_tenths_ = tenths;
        log_t("Pressure reading: %.1f bar", static_cast<double>(channel_.Value()));
    }
}

void OilPressureSensor::SetUpdateRate(uint32_t sample_ms)
{
    channel_.SetSampleMs(sample_ms);
}

void OilPressureSensor::SetCalibration(float offset, float scale)
{
    channel_.SetCalibration({offset, scale});
}
