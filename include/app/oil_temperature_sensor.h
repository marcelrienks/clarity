#pragma once

#include <cstdint>

#include "clarity/core/analog_channel.h"
#include "clarity/core/analog_front_end.h"
#include "clarity/core/bosch_0261230482.h"
#include "clarity/core/error_log.h"
#include "hal/board.h"
#include "hal/board_io.h"

namespace clarity
{

/**
 * @class OilTemperatureSensor
 * @brief Oil temperature in degrees Celsius (float), from the sender on the temperature pin
 *
 * @details Reads the pin in millivolts and feeds an AnalogChannel (window average, IIR filter), which maps
 * the voltage to degrees Celsius with SENDER and applies the user calibration in degrees Celsius. Unit
 * conversion is a presentation matter and does not happen here (Q-03).
 *
 * @note SENDER is the Bosch 0 261 230 482 NTC table (Q-02), built from the datasheet resistances and the
 * board's 4.7 kOhm pull-up to 3.3 V (`clarity/core/analog_front_end.h`, docs/hardware.md). Pin voltage runs from
 * 2.99 V at -40 C to 0.04 V at 150 C and cannot exceed 3.3 V.
 */
class OilTemperatureSensor
{
  public:
    /// Sender table, ascending millivolts at the pin to degrees Celsius (hot is low voltage)
    static constexpr auto SENDER_POINTS = clarity::core::MakeNtcTable(
        clarity::core::bosch_0261230482::TEMPERATURE_NTC, clarity::core::front_end::TEMPERATURE_PULLUP_OHM,
        clarity::core::front_end::TEMPERATURE_PULLUP_SUPPLY_MV);

    /// Sender characteristic: millivolts at the pin to degrees Celsius, held at -40 and 150 C
    static constexpr clarity::core::TableTransfer SENDER{SENDER_POINTS.data(), SENDER_POINTS.size()};

    /// Raw input limits in millivolts at the pin. A window mean outside them is an open or shorted sender and
    /// raises one SensorImplausible warning. The upper limit is below ADC saturation (Q-18); both are placeholders
    /// until bench calibration.
    static constexpr clarity::core::PlausibleRange LIMITS = clarity::core::front_end::TEMPERATURE_LIMITS;

    OilTemperatureSensor(clarity::hal::BoardIo &board_io, clarity::core::ErrorLog &errors, uint32_t sample_ms = 500);

    /// Takes one ADC sample; the channel closes a window every sample period
    void Update(uint32_t now);

    /// True once the first window has produced a value
    bool HasValue() const
    {
        return channel_.HasValue();
    }

    /// Filtered, calibrated temperature in degrees Celsius
    float Celsius() const
    {
        return channel_.Value();
    }

    void SetUpdateRate(uint32_t sample_ms);

    /// Offset and scale in degrees Celsius: celsius = sender * scale + offset
    void SetCalibration(float offset, float scale);

  private:
    clarity::hal::BoardIo &board_io_;
    clarity::core::ErrorLog &errors_;
    clarity::core::AnalogChannel channel_;
    bool fault_reported_ = false;      ///< One warning per implausible episode; re-armed by a plausible window
    int32_t last_degrees_ = INT32_MIN; ///< Last logged value in whole degrees, for the [T] line
};

} // namespace clarity
