#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "clarity/core/types.h"

namespace clarity::core
{
/// One bit per entry of SCREEN_ORDER: bit i is SCREEN_ORDER[i]. Stored as an NVS int per mount, so a bit must keep
/// its meaning across releases. Config has no bit: it is always present and always last (Q-43)
using ScreenMask = uint16_t;

/// The fixed screen order (Q-25). Append-only: a stored mask bit must never change meaning
inline constexpr PanelId SCREEN_ORDER[] = {PanelId::Oil,    PanelId::Readout, PanelId::Pressure,  PanelId::Temperature,
                                           PanelId::WarmUp, PanelId::Session, PanelId::Stopwatch, PanelId::LapTimer};

inline constexpr size_t SCREEN_COUNT = sizeof(SCREEN_ORDER) / sizeof(SCREEN_ORDER[0]);

static_assert(SCREEN_COUNT <= sizeof(ScreenMask) * 8, "every screen needs a bit in ScreenMask");
// Each entry at its released index. Add new screens at the end and extend this list; never reorder
static_assert(SCREEN_ORDER[0] == PanelId::Oil && SCREEN_ORDER[1] == PanelId::Readout &&
                  SCREEN_ORDER[2] == PanelId::Pressure && SCREEN_ORDER[3] == PanelId::Temperature &&
                  SCREEN_ORDER[4] == PanelId::WarmUp && SCREEN_ORDER[5] == PanelId::Session &&
                  SCREEN_ORDER[6] == PanelId::Stopwatch && SCREEN_ORDER[7] == PanelId::LapTimer,
              "SCREEN_ORDER is append-only");

inline constexpr ScreenMask SCREEN_OIL = 1U << 0U;

/// Every bit that names a screen
inline constexpr ScreenMask ALL_SCREENS = static_cast<ScreenMask>((1U << SCREEN_COUNT) - 1U);

/// The screens that have a panel. Widened as phases 4 to 7 add screens, in the same commit as the panel
inline constexpr ScreenMask IMPLEMENTED = SCREEN_OIL;

/// The bit of a screen in SCREEN_ORDER; 0 for Config and for panels that are not screens
constexpr ScreenMask ScreenBit(PanelId panel) noexcept
{
    for (size_t i = 0; i < SCREEN_COUNT; ++i)
    {
        if (SCREEN_ORDER[i] == panel)
        {
            return static_cast<ScreenMask>(1U << i);
        }
    }
    return 0;
}

/// True for the screens in SCREEN_ORDER and for Config; false for the splash and the notification panels
constexpr bool IsScreen(PanelId panel) noexcept
{
    return panel == PanelId::Config || ScreenBit(panel) != 0;
}

/// Screens with an active mode: a long press in view mode activates them (Q-44). Others flash "no actions"
constexpr bool HasActions(PanelId screen) noexcept
{
    return screen == PanelId::Config || screen == PanelId::Stopwatch || screen == PanelId::LapTimer;
}

/// The screens that take part in the order: the stored mask plus the forced screens (the mount profile's, V-06),
/// limited to the screens that exist. Bits outside SCREEN_ORDER are dropped
constexpr ScreenMask Effective(ScreenMask stored, ScreenMask forced) noexcept
{
    return static_cast<ScreenMask>((stored | forced) & IMPLEMENTED);
}

/// The enabled screens in order, then Config
struct ScreenOrder
{
    std::array<PanelId, SCREEN_COUNT + 1> screens{};
    size_t count = 0;
};

constexpr ScreenOrder Order(ScreenMask effective) noexcept
{
    ScreenOrder order;
    for (size_t i = 0; i < SCREEN_COUNT; ++i)
    {
        if ((effective & (1U << i)) != 0)
        {
            order.screens[order.count++] = SCREEN_ORDER[i];
        }
    }
    order.screens[order.count++] = PanelId::Config;
    return order;
}

/// The enabled screens plus Config, so at least 1
constexpr size_t Count(ScreenMask effective) noexcept
{
    return Order(effective).count;
}

/// The first enabled screen, else Config (an empty mask is allowed: Config alone)
constexpr PanelId First(ScreenMask effective) noexcept
{
    return Order(effective).screens[0];
}

/// The screen after `current` in the order, Config last, wrapping to the first. `current` need not be enabled (a
/// mask change while it is shown): the next enabled screen after its place in SCREEN_ORDER follows. From Config, or
/// from a panel that is not a screen, the first screen follows
constexpr PanelId Next(ScreenMask effective, PanelId current) noexcept
{
    const ScreenMask bit = ScreenBit(current);
    if (bit == 0)
    {
        return First(effective);
    }
    for (size_t i = 0; i < SCREEN_COUNT; ++i)
    {
        if ((1U << i) > bit && (effective & (1U << i)) != 0)
        {
            return SCREEN_ORDER[i];
        }
    }
    return PanelId::Config;
}
} // namespace clarity::core
