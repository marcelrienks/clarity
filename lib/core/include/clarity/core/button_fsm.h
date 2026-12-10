#pragma once

#include <cstdint>

#include "clarity/core/types.h"

namespace clarity::core
{
/// Turns a debounced button level into press events: Idle -> Pressed -> LongFired.
/// A short press is emitted on release when min_short_ms <= held < long_press_ms.
/// A long press is emitted once, while the button is still held, when held reaches long_press_ms.
/// Cancel() drops the press in progress (Q-52): Pressed or LongFired -> Cancelled, which waits for the release.
class ButtonFsm
{
  public:
    constexpr ButtonFsm(uint32_t min_short_ms, uint32_t long_press_ms) noexcept
        : min_short_ms_(min_short_ms), long_press_ms_(long_press_ms)
    {
    }

    /// Thresholds apply to the press in progress as well as to later presses
    constexpr void SetThresholds(uint32_t min_short_ms, uint32_t long_press_ms) noexcept
    {
        min_short_ms_ = min_short_ms;
        long_press_ms_ = long_press_ms;
    }

    /// Feed the debounced level on every loop pass. Returns the event completed by this sample, if any.
    constexpr ButtonEvent Update(uint32_t now, bool pressed) noexcept
    {
        switch (state_)
        {
            case State::Idle:
                if (pressed)
                {
                    state_ = State::Pressed;
                    pressed_at_ = now;
                }
                return ButtonEvent::None;

            case State::Pressed:
            {
                const uint32_t held = now - pressed_at_;
                if (held >= long_press_ms_)
                {
                    state_ = pressed ? State::LongFired : State::Idle;
                    press_start_ = pressed_at_;
                    return ButtonEvent::Long;
                }
                if (!pressed)
                {
                    state_ = State::Idle;
                    if (held < min_short_ms_)
                    {
                        return ButtonEvent::None;
                    }
                    press_start_ = pressed_at_;
                    return ButtonEvent::Short;
                }
                return ButtonEvent::None;
            }

            case State::LongFired:
            case State::Cancelled:
                if (!pressed)
                {
                    state_ = State::Idle;
                }
                return ButtonEvent::None;
        }
        return ButtonEvent::None;
    }

    /// Drops the press in progress: nothing is reported until the button is released (Q-52).
    /// True when a press was in progress (down, whether or not its long press fired)
    constexpr bool Cancel() noexcept
    {
        if (state_ == State::Pressed || state_ == State::LongFired)
        {
            state_ = State::Cancelled;
            return true;
        }
        return false;
    }

    /// When the button went down for the press last reported (valid with a Short or Long event, Q-55)
    constexpr uint32_t PressStart() const noexcept
    {
        return press_start_;
    }

  private:
    enum class State : uint8_t
    {
        Idle,
        Pressed,
        LongFired,
        Cancelled ///< Press dropped by Cancel(); waits for the release
    };

    uint32_t min_short_ms_;
    uint32_t long_press_ms_;
    uint32_t pressed_at_ = 0;
    uint32_t press_start_ = 0; ///< pressed_at_ of the press last reported
    State state_ = State::Idle;
};
} // namespace clarity::core
