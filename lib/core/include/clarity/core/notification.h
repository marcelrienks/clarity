#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "clarity/core/display_policy.h"
#include "clarity/core/error_log.h"
#include "clarity/core/types.h"

namespace clarity::core
{
/// Notification sources in priority order (Q-37): a lower value shows first
enum class Source : uint8_t
{
    OilPressure,
    OilTemperature,
    Error,
    Key,
    Lock,
    None
};

/// The conditions of the held sources, built every pass by the shell
struct Conditions
{
    bool oil_pressure_low = false;     ///< The oil alarm is fired and not yet cleared
    bool oil_temperature_high = false; ///< Likewise
    VehicleInputs vehicle{};           ///< After the line hold (Q-50) and the profile
};

/// What is shown, with enough identity to tell one notification from another (Q-58)
struct Shown
{
    Source source = Source::None;
    KeyState key = KeyState::Inactive; ///< Key only
    uint32_t error_serial = 0;         ///< Error only: the ErrorLog serial of the entry shown

    constexpr bool operator==(const Shown &other) const noexcept
    {
        return source == other.source && key == other.key && error_serial == other.error_serial;
    }
    constexpr bool operator!=(const Shown &other) const noexcept
    {
        return !(*this == other);
    }
};

/// The state of the held sources (oil alarms, key, lock). A held source shows while its condition holds and a press
/// dismisses it until the condition clears. The latched source, errors, is the ErrorLog itself: nothing is stored
/// twice, and Top() derives the shown notification from both every pass. No source is held back by the screen
/// that is active (Q-53) and none has an acknowledged state of its own (Q-57)
class Notifications
{
  public:
    /// Every pass. A dismissed held source re-arms when its condition has cleared (the condition already carries
    /// the clearing rule: the line hold, the alarm margin). Key also re-arms when the key state changes
    void Update(const Conditions &conditions) noexcept
    {
        const KeyState key = KeyOf(conditions.vehicle);
        Track(Source::OilPressure, conditions.oil_pressure_low);
        Track(Source::OilTemperature, conditions.oil_temperature_high);
        Track(Source::Key, key != KeyState::Inactive);
        Track(Source::Lock, conditions.vehicle.lock);
        if (key != last_key_)
        {
            held_[Index(Source::Key)].dismissed = false;
            last_key_ = key;
        }
    }

    /// The top active, undismissed notification; for Error the log's top entry. Source::None when there is none
    Shown Top(const ErrorLog &errors) const noexcept
    {
        return Find(&errors);
    }

    /// As Top() with no error log: what shows at boot, before any error can exist
    Shown TopHeld() const noexcept
    {
        return Find(nullptr);
    }

    /// A press on a held source. Ignored for Error and None, and for a source that is not active
    void Dismiss(Source held) noexcept
    {
        if (IsHeld(held) && held_[Index(held)].active)
        {
            held_[Index(held)].dismissed = true;
        }
    }

    /// A press on what is shown: an error entry is removed from the log, a held source is dismissed
    void Dismiss(const Shown &shown, ErrorLog &errors) noexcept
    {
        if (shown.source == Source::Error)
        {
            errors.RemoveSerial(shown.error_serial);
            return;
        }
        Dismiss(shown.source);
    }

    /// A long press, held part: every active held source is dismissed
    void DismissAllHeld() noexcept
    {
        for (Held &held : held_)
        {
            if (held.active)
            {
                held.dismissed = true;
            }
        }
    }

    /// A long press: the errors are cleared and every held source dismissed
    void DismissAll(ErrorLog &errors) noexcept
    {
        errors.Clear();
        DismissAllHeld();
    }

  private:
    Shown Find(const ErrorLog *errors) const noexcept
    {
        Shown shown;
        for (const Source source :
             {Source::OilPressure, Source::OilTemperature, Source::Error, Source::Key, Source::Lock})
        {
            if (source == Source::Error)
            {
                if (errors != nullptr)
                {
                    const size_t top = errors->Top();
                    if (top < errors->Count())
                    {
                        shown.source = Source::Error;
                        shown.error_serial = errors->At(top).serial;
                        return shown;
                    }
                }
                continue;
            }
            const Held &held = held_[Index(source)];
            if (held.active && !held.dismissed)
            {
                shown.source = source;
                if (source == Source::Key)
                {
                    shown.key = last_key_;
                }
                return shown;
            }
        }
        return shown;
    }

    struct Held
    {
        bool active = false;
        bool dismissed = false;
    };

    static constexpr bool IsHeld(Source source) noexcept
    {
        return source == Source::OilPressure || source == Source::OilTemperature || source == Source::Key ||
               source == Source::Lock;
    }

    /// OilPressure, OilTemperature, Key, Lock map to 0 to 3
    static constexpr size_t Index(Source source) noexcept
    {
        return source == Source::Key ? 2U : source == Source::Lock ? 3U : static_cast<size_t>(source);
    }

    /// Present wins over not present (v2 ResolveDisplay)
    static constexpr KeyState KeyOf(const VehicleInputs &vehicle) noexcept
    {
        if (vehicle.key_present)
        {
            return KeyState::Present;
        }
        return vehicle.key_not_present ? KeyState::NotPresent : KeyState::Inactive;
    }

    void Track(Source source, bool condition) noexcept
    {
        Held &held = held_[Index(source)];
        held.active = condition;
        if (!condition)
        {
            held.dismissed = false;
        }
    }

    std::array<Held, 4> held_{};
    KeyState last_key_ = KeyState::Inactive;
};

/// The theme for what is shown: Error for the oil alarms and errors, otherwise the lights theme (Q-05, Q-46)
constexpr ThemeId ThemeFor(Source shown, bool lights) noexcept
{
    if (shown == Source::OilPressure || shown == Source::OilTemperature || shown == Source::Error)
    {
        return ThemeId::Error;
    }
    return lights ? ThemeId::Night : ThemeId::Day;
}
} // namespace clarity::core
