#pragma once

#include <cstdint>

#include "app/oil_pressure_sensor.h"
#include "app/oil_temperature_sensor.h"
#include "clarity/core/error_log.h"
#include "clarity/core/settings.h"
#include "clarity/core/types.h"
#include "hal/board_io.h"

namespace clarity
{

/**
 * @class OilSensors
 * @brief Owns the oil pressure and temperature sensors and samples them on every loop pass (Q-21)
 *
 * @details Built by App after BoardIo. Sampling does not depend on the panel on screen, so a `SensorImplausible`
 * warning is raised whichever panel is shown and the filters stay current. The panels get the readings by value
 * (`core::OilReadings`) and know nothing of the sensors or the board.
 */
class OilSensors
{
  public:
    OilSensors(clarity::hal::BoardIo &board_io, clarity::core::ErrorLog &errors);

    /// Samples both sensors once; each closes a window every sample period and may report a warning
    void Update(uint32_t now);

    /// Hands the per-sensor sample period, offset and scale to the sensors. Does nothing when the settings
    /// are the ones already applied
    void ApplySettings(const clarity::core::Settings &settings);

    /// The latest filtered, calibrated readings
    clarity::core::OilReadings Readings() const;

  private:
    OilPressureSensor pressure_;
    OilTemperatureSensor temperature_;
    clarity::core::Settings applied_{};
    bool has_applied_ = false;
};

} // namespace clarity
