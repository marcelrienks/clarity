#pragma once

#include <cstdint>

#include "clarity/core/input_sampler.h"
#include "definitions/constants.h"
#include "hal/board_io.h"

namespace clarity
{

/**
 * @class Inputs
 * @brief Reads the input pins once per loop pass and feeds clarity::core::InputSampler (A-03)
 *
 * @details Nothing here uses interrupts or reports events itself: the loop calls Sample() once,
 * then reads Vehicle(), Button() and DebugErrorEdge(). Begin() seeds every input from its first
 * raw read, so a key or lock that is active at boot is seen at once and the "no splash" decision
 * (restructure.md 2.1) can use it. The debug error line (GPIO 34) is read only with CLARITY_DEBUG;
 * it has no internal pull (see InputSampler for the stability rule).
 *
 * Registers the Button configuration section (debounce and long press times); the loop reads the long
 * press time every pass and passes it to SetButtonThresholds(). The debounce comes from the typed settings
 * (SetButtonDebounce()).
 */
class Inputs
{
  public:
    explicit Inputs(clarity::hal::BoardIo &gpio) noexcept : gpio_(gpio)
    {
    }

    /// Configure the pins and seed every input from its first read
    void Begin(uint32_t now);

    /// Read the pins and advance the debouncers and the button state machine
    void Sample(uint32_t now);

    clarity::core::VehicleInputs Vehicle() const noexcept
    {
        return sampler_.Vehicle();
    }

    clarity::core::ButtonEvent Button() const noexcept
    {
        return sampler_.Button();
    }

    /// Always false without CLARITY_DEBUG
    bool DebugErrorEdge() const noexcept
    {
        return sampler_.DebugErrorEdge();
    }

    void SetButtonThresholds(uint32_t min_short_ms, uint32_t long_press_ms) noexcept
    {
        sampler_.SetButtonThresholds(min_short_ms, long_press_ms);
    }

    /// Contact debounce of the button in ms (Q-04)
    void SetButtonDebounce(uint32_t stable_ms) noexcept
    {
        sampler_.SetButtonDebounce(stable_ms);
    }

  private:
    clarity::core::RawInputs Read();

    clarity::hal::BoardIo &gpio_;
    clarity::core::InputSampler sampler_;
};

} // namespace clarity
