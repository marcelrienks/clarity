#pragma once

#include <cstdint>

#include "clarity/core/analog_channel.h"
#include "hal/board.h"
#include "hal/board_io.h"

/**
 * @class OilPressureSensor
 * @brief Oil pressure in bar (float), from the sender on the pressure pin
 *
 * @details Reads the pin in millivolts and feeds an AnalogChannel (window average, IIR filter), which maps
 * the voltage to bar with SENDER and applies the user calibration in bar. Unit conversion is a presentation
 * matter and does not happen here (Q-01, Q-03).
 *
 * @note SENDER is the bench potentiometer characteristic (0 V = 0 bar, 3.3 V = 10 bar). Replace it with the
 * real sender's datasheet values once the sender is chosen (todo 8.6, bench calibration).
 */
class OilPressureSensor
{
  public:
    /// Sender characteristic: millivolts at the pin to bar. Held inside 0 to 10 bar
    static constexpr clarity::core::LinearTransfer SENDER{0.f, 3300.f, 0.f, 10.f};

    explicit OilPressureSensor(clarity::hal::BoardIo &board_io, uint32_t sample_ms = 500);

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
    clarity::core::AnalogChannel channel_;
    int32_t last_tenths_ = INT32_MIN; ///< Last logged value in 0.1 bar, for the [T] line
};
