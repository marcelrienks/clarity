#pragma once

#include "clarity/core/analog_channel.h"

/// Bosch 0 261 230 482, liquid pressure and temperature combined sensor (Bosch Trapezoid connector,
/// mating connector F 02U B00 751-01). Source: docs/datasheets/Bosch_Trapetz _Data_Sheet.pdf. The
/// temperature table is identical to the PST-F 1 datasheet (data_sheet_70496907_...pdf), checked at the
/// 10 C points.
///
/// Pressure: 0 to 10 bar, 0.5 to 4.5 V ratiometric to a 5 V supply (4.75 to 5.25 V).
/// Temperature: NTC to ground on pin 5, needs an external pull-up; Bosch states 4.6 kOhm as optimal.
namespace clarity::core::bosch_0261230482
{
/// Pressure output at the sender's 5 V supply: 0.5 V at 0 bar to 4.5 V at the 10 bar full scale (ratiometric)
inline constexpr float PRESSURE_MV_LOW = 500.f;
inline constexpr float PRESSURE_MV_HIGH = 4500.f;
inline constexpr float PRESSURE_BAR_MAX = 10.f;

/// Datasheet optimum pull-up for the temperature pin, ohms (the board uses the nearest standard value, see
/// analog_front_end.h)
inline constexpr float TEMPERATURE_PULLUP_OPTIMUM_OHM = 4600.f;

/// NTC resistance per temperature, datasheet order (cold to hot)
inline constexpr NtcPoint TEMPERATURE_NTC[] = {
    {-40.f, 44864.f}, {-30.f, 25524.f}, {-20.f, 15067.f}, {-10.f, 9195.f}, {0.f, 5784.f},
    {10.f, 3740.f},   {20.f, 2480.f},   {30.f, 1683.f},   {40.f, 1167.f},  {50.f, 824.f},
    {60.f, 594.f},    {70.f, 434.9f},   {80.f, 323.4f},   {90.f, 244.f},   {100.f, 186.6f},
    {110.f, 144.5f},  {120.f, 113.3f},  {130.f, 89.9f},   {140.f, 71.9f},  {150.f, 58.1f},
};
} // namespace clarity::core::bosch_0261230482
