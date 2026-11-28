#pragma once

#include <cstddef>
#include <cstdint>

#include "clarity/core/types.h"
#include "clarity/core/units.h"

namespace clarity::core
{
/// Allowed values per setting (restructure.md 2.5, Q-04, Q-15). Values outside these lists are invalid.
namespace setting_options
{
inline constexpr PanelId DEFAULT_PANELS[] = {PanelId::Oil, PanelId::Config};
inline constexpr PressureUnit PRESSURE_UNITS[] = {PressureUnit::Bar, PressureUnit::Psi, PressureUnit::Kpa};
inline constexpr TemperatureUnit TEMPERATURE_UNITS[] = {TemperatureUnit::Celsius, TemperatureUnit::Fahrenheit};
inline constexpr uint16_t SAMPLE_MS[] = {250, 500, 1000, 2000};
inline constexpr float OFFSETS[] = {-5.0f, -2.0f, -1.0f, -0.5f, 0.0f, 0.5f, 1.0f, 2.0f, 5.0f};
inline constexpr float SCALES[] = {0.9f, 0.95f, 1.0f, 1.05f, 1.1f};
inline constexpr uint8_t DEADBAND_PCT[] = {1, 3, 5};
inline constexpr uint8_t BRIGHTNESS_PCT[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
inline constexpr uint16_t DEBOUNCE_MS[] = {20, 50, 100};
inline constexpr uint16_t LONG_PRESS_MS[] = {1000, 1500, 2000, 3000};
inline constexpr uint16_t SPLASH_MS[] = {1500, 1750, 2000, 2500};
} // namespace setting_options

/// Settings of one analogue sensor. Offset and scale apply to the base-unit reading (6.5).
template <typename UnitT> struct SensorSettings
{
    UnitT unit{};
    uint16_t sampleMs = 500;
    float offset = 0.0f;
    float scale = 1.0f;
    uint8_t deadbandPct = 3;

    constexpr bool operator==(const SensorSettings &o) const noexcept
    {
        return unit == o.unit && sampleMs == o.sampleMs && offset == o.offset && scale == o.scale &&
               deadbandPct == o.deadbandPct;
    }
    constexpr bool operator!=(const SensorSettings &o) const noexcept
    {
        return !(*this == o);
    }
};

/// Every user setting, typed. Defaults are the values a fresh device starts with.
/// `system.update_rate` is gone (Q-16): each sensor has its own sample rate.
struct Settings
{
    PanelId defaultPanel = PanelId::Oil;
    bool showSplash = true;
    uint8_t brightnessPct = 100; ///< Q-15: 100, the level the device always ran at
    SensorSettings<PressureUnit> pressure{};
    SensorSettings<TemperatureUnit> temperature{};
    uint16_t debounceMs = 50; ///< Q-04: contact debounce
    uint16_t longPressMs = 1500;
    uint16_t splashMs = 1500;

    constexpr bool operator==(const Settings &o) const noexcept
    {
        return defaultPanel == o.defaultPanel && showSplash == o.showSplash && brightnessPct == o.brightnessPct &&
               pressure == o.pressure && temperature == o.temperature && debounceMs == o.debounceMs &&
               longPressMs == o.longPressMs && splashMs == o.splashMs;
    }
    constexpr bool operator!=(const Settings &o) const noexcept
    {
        return !(*this == o);
    }
};

/// True when `value` is one of `list`
template <typename T, size_t N> constexpr bool IsOneOf(T value, const T (&list)[N]) noexcept
{
    for (size_t i = 0; i < N; ++i)
    {
        if (list[i] == value)
        {
            return true;
        }
    }
    return false;
}

/// Float variant: tolerant of the rounding a stored float may carry
template <size_t N> constexpr bool IsOneOf(float value, const float (&list)[N]) noexcept
{
    for (size_t i = 0; i < N; ++i)
    {
        const float d = value - list[i];
        if ((d < 0.0f ? -d : d) < 1e-4f)
        {
            return true;
        }
    }
    return false;
}
} // namespace clarity::core
