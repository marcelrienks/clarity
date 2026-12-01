#pragma once

#include <cstdint>

#include "clarity/core/analog_channel.h"
#include "clarity/core/error_log.h"
#include "hal/board.h"
#include "hal/board_io.h"

/**
 * @class OilTemperatureSensor
 * @brief Oil temperature in degrees Celsius (float), from the sender on the temperature pin
 *
 * @details Reads the pin in millivolts and feeds an AnalogChannel (window average, IIR filter), which maps
 * the voltage to degrees Celsius with SENDER and applies the user calibration in degrees Celsius. Unit
 * conversion is a presentation matter and does not happen here (Q-03).
 *
 * @note SENDER is linear for now (Q-02): the bench potentiometer characteristic, 0 V = 0 C, 3.3 V = 120 C.
 * The Bosch 0 261 230 482 NTC lookup table replaces it in todo 8.7.
 */
class OilTemperatureSensor
{
  public:
    /// Sender characteristic: millivolts at the pin to degrees Celsius. Held inside 0 to 120 C
    static constexpr clarity::core::LinearTransfer SENDER{0.f, 3300.f, 0.f, 120.f};

    /// Raw input limits in millivolts at the pin. A window mean outside them is an open or shorted sender and
    /// raises one SensorImplausible warning. Placeholders until bench calibration (todo 8.6).
    static constexpr clarity::core::PlausibleRange LIMITS{100, 3200};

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
    bool fault_reported_ = false;     ///< One warning per implausible episode; re-armed by a plausible window
    int32_t last_degrees_ = INT32_MIN; ///< Last logged value in whole degrees, for the [T] line
};
