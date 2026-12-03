#pragma once

#include <cstdint>

#include "clarity/core/analog_channel.h"
#include "clarity/core/analog_front_end.h"
#include "clarity/core/error_log.h"
#include "hal/board.h"
#include "hal/board_io.h"

namespace clarity
{

/**
 * @class OilPressureSensor
 * @brief Oil pressure in bar (float), from the sender on the pressure pin
 *
 * @details Reads the pin in millivolts and feeds an AnalogChannel (window average, IIR filter), which maps
 * the voltage to bar with SENDER and applies the user calibration in bar. Unit conversion is a presentation
 * matter and does not happen here (Q-01, Q-03).
 *
 * @note SENDER is the Bosch 0 261 230 482 characteristic, 0.5 to 4.5 V = 0 to 10 bar on a 5 V supply, seen through
 * the board's 10k/20k divider (`clarity/core/analog_front_end.h`, docs/hardware.md): 333 to 3000 mV at the pin.
 * The sender is ratiometric to its supply, so a 5 V rail off by 5 % shifts the reading by about 5 %.
 */
class OilPressureSensor
{
  public:
    /// Sender characteristic: millivolts at the pin to bar. Held inside 0 to 10 bar
    static constexpr clarity::core::LinearTransfer SENDER = clarity::core::front_end::PRESSURE_TRANSFER;

    /// Raw input limits in millivolts at the pin. A window mean outside them is an open or shorted sender and
    /// raises one SensorImplausible warning. Below 150 mV is a short (the sender never goes under 0.5 V), above
    /// 3050 mV (below ADC saturation, Q-18) an open, stuck-high or over-range signal.
    static constexpr clarity::core::PlausibleRange LIMITS = clarity::core::front_end::PRESSURE_LIMITS;

    OilPressureSensor(clarity::hal::BoardIo &board_io, clarity::core::ErrorLog &errors, uint32_t sample_ms = 500);

    /// Takes one ADC sample; the channel closes a window every sample period
    void Update(uint32_t now);

    /// True once the first window has produced a value
    bool HasValue() const
    {
        return channel_.HasValue();
    }

    /// Filtered, calibrated pressure in bar
    float Bar() const
    {
        return channel_.Value();
    }

    void SetUpdateRate(uint32_t sample_ms);

    /// Offset and scale in bar: bar = sender * scale + offset
    void SetCalibration(float offset, float scale);

  private:
    clarity::hal::BoardIo &board_io_;
    clarity::core::ErrorLog &errors_;
    clarity::core::AnalogChannel channel_;
    bool fault_reported_ = false;     ///< One warning per implausible episode; re-armed by a plausible window
    int32_t last_tenths_ = INT32_MIN; ///< Last logged value in 0.1 bar, for the [T] line
};

} // namespace clarity
