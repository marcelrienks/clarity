#pragma once

#include <cstdint>

namespace clarity::hal
{
/// Pin reads for the board (A-06). A concrete class with no interface: sensors and `Inputs` take a
/// `BoardIo&`, and native tests do not touch it because the logic they cover is in `lib/core`.
///
/// Single task: everything runs on the Arduino loop task (C-09).
class BoardIo
{
  public:
    BoardIo() = default;
    BoardIo(const BoardIo &) = delete;
    BoardIo &operator=(const BoardIo &) = delete;

    /// Configures the ADC (resolution and attenuation from `board.h`) once. Call before the first analog read.
    void Begin();

    /// Configures a digital pin (`INPUT`, `INPUT_PULLDOWN`, ...)
    void PinMode(int pin, int mode);

    bool DigitalRead(int pin);

    /// Raw ADC counts (0 to 4095 at 12 bits)
    uint16_t AnalogRead(int pin);

    /// Pin voltage in millivolts, eFuse-calibrated by the Arduino core
    uint16_t AnalogReadMilliVolts(int pin);
};
} // namespace clarity::hal
