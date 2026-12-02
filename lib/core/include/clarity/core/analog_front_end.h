#pragma once

#include "clarity/core/analog_channel.h"
#include "clarity/core/bosch_0261230482.h"

/// How the Bosch 0 261 230 482 signals reach the ESP32 ADC (board design, docs/hardware.md).
/// The sender runs on 5 V and the ADC tolerates 3.3 V, so both signals are conditioned:
///  - Pressure (GPIO 36): resistor divider 10 kOhm (top) and 20 kOhm (bottom), ratio 2/3.
///    0.5 to 4.5 V from the sender becomes 0.333 to 3.0 V at the pin.
///  - Temperature (GPIO 39): the NTC is pulled up to the 3.3 V rail with 4.7 kOhm (nearest E12/E24 value to
///    Bosch's 4.6 kOhm optimum), so the pin cannot exceed 3.3 V even with the sender unplugged.
/// Both are followed by the RC filter from the assembly notes (10 kOhm + 100 nF); it adds no DC error because
/// the ADC input draws almost no current. Changing the circuit means changing only these constants.
namespace clarity::core::front_end
{
inline constexpr float PRESSURE_DIVIDER_TOP_OHM = 10000.f;
inline constexpr float PRESSURE_DIVIDER_BOTTOM_OHM = 20000.f;
inline constexpr float PRESSURE_DIVIDER_RATIO =
    PRESSURE_DIVIDER_BOTTOM_OHM / (PRESSURE_DIVIDER_TOP_OHM + PRESSURE_DIVIDER_BOTTOM_OHM);

inline constexpr float TEMPERATURE_PULLUP_OHM = 4700.f;
inline constexpr float TEMPERATURE_PULLUP_SUPPLY_MV = 3300.f;

/// Pressure at the pin: millivolts to bar, from the datasheet characteristic through the divider
inline constexpr LinearTransfer PRESSURE_TRANSFER{bosch_0261230482::PRESSURE_MV_LOW * PRESSURE_DIVIDER_RATIO,
                                                  bosch_0261230482::PRESSURE_MV_HIGH * PRESSURE_DIVIDER_RATIO, 0.f,
                                                  bosch_0261230482::PRESSURE_BAR_MAX};
} // namespace clarity::core::front_end
