#pragma once

#include <cstdint>

#include "clarity/core/button_fsm.h"
#include "clarity/core/debounced_input.h"
#include "clarity/core/display_policy.h"
#include "clarity/core/types.h"

namespace clarity::core
{
/// One raw read of every input line, as the hal sees it
struct RawInputs
{
    bool key_present = false;
    bool key_not_present = false;
    bool lock = false;
    bool lights = false;
    bool button = false;
    bool debug_error = false; ///< Leave false on builds without the debug line
};

/// Holds a debounced line on until it has read off for `hold_ms` (Q-50), so a blinking lamp reads as one steady on.
/// The hold starts when the debounced line goes off and restarts if it comes back on. Elapsed time uses unsigned
/// subtraction, so it is correct across the 32-bit millisecond wrap.
class LineHold
{
  public:
    explicit constexpr LineHold(uint32_t hold_ms) noexcept : hold_ms_(hold_ms)
    {
    }

    constexpr void Update(uint32_t now, bool debounced) noexcept
    {
        if (debounced)
        {
            held_ = true;
            off_timing_ = false;
            return;
        }
        if (!held_)
        {
            return;
        }
        if (!off_timing_)
        {
            off_timing_ = true;
            off_since_ = now;
        }
        if (now - off_since_ >= hold_ms_)
        {
            held_ = false;
            off_timing_ = false;
        }
    }

    /// The held value: on from the first debounced on until debounced off for `hold_ms`
    constexpr bool State() const noexcept
    {
        return held_;
    }

  private:
    uint32_t hold_ms_;
    uint32_t off_since_ = 0;
    bool held_ = false;
    bool off_timing_ = false;
};

/// Debounces the vehicle lines and the button and turns the button into press events.
/// Begin() seeds every input from its first read, so a line active at boot is seen at once.
/// Key present, key not present and lock are held on after the debounce until they have been off for
/// `LINE_OFF_HOLD_MS` (Q-50); the lights line is not held.
/// The debug line is not debounced by time: it counts as a rising edge after `debug_stable_samples`
/// consecutive high samples (it floats without an external pull-down), and a line already high at
/// Begin() is not an edge.
class InputSampler
{
  public:
    static constexpr uint32_t VEHICLE_DEBOUNCE_MS = 30;
    static constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
    static constexpr uint32_t DEFAULT_MIN_SHORT_MS = 50;
    static constexpr uint32_t DEFAULT_LONG_PRESS_MS = 1500;
    static constexpr uint8_t DEBUG_STABLE_SAMPLES = 3;
    static constexpr uint32_t LINE_OFF_HOLD_MS = 2000;

    void Begin(uint32_t now, const RawInputs &raw) noexcept
    {
        SampleLines(now, raw);
        debug_high_ = raw.debug_error;
        debug_count_ = raw.debug_error ? DEBUG_STABLE_SAMPLES : 0;
    }

    void Sample(uint32_t now, const RawInputs &raw) noexcept
    {
        SampleLines(now, raw);
        button_event_ = button_fsm_.Update(now, button_.State());

        debug_edge_ = false;
        if (!raw.debug_error)
        {
            debug_count_ = 0;
            debug_high_ = false;
        }
        else if (debug_count_ < DEBUG_STABLE_SAMPLES)
        {
            ++debug_count_;
            if (debug_count_ == DEBUG_STABLE_SAMPLES && !debug_high_)
            {
                debug_high_ = true;
                debug_edge_ = true;
            }
        }
    }

    constexpr VehicleInputs Vehicle() const noexcept
    {
        return {key_present_hold_.State(), key_not_present_hold_.State(), lock_hold_.State(), lights_.State()};
    }

    /// The event completed by the last Sample(); None on most passes
    constexpr ButtonEvent Button() const noexcept
    {
        return button_event_;
    }

    /// Drops the button press in progress (ButtonFsm::Cancel). True when a press was in progress
    constexpr bool CancelPress() noexcept
    {
        return button_fsm_.Cancel();
    }

    /// When the button went down for the press last reported (valid with a Short or Long event)
    constexpr uint32_t PressStart() const noexcept
    {
        return button_fsm_.PressStart();
    }

    /// True for the one Sample() that saw a stable rising edge on the debug line
    constexpr bool DebugErrorEdge() const noexcept
    {
        return debug_edge_;
    }

    constexpr void SetButtonThresholds(uint32_t min_short_ms, uint32_t long_press_ms) noexcept
    {
        button_fsm_.SetThresholds(min_short_ms, long_press_ms);
    }

    /// Contact debounce of the button (20, 50 or 100 ms). Vehicle lines keep their own period
    constexpr void SetButtonDebounce(uint32_t stable_ms) noexcept
    {
        button_.SetStableMs(stable_ms);
    }

  private:
    void SampleLines(uint32_t now, const RawInputs &raw) noexcept
    {
        key_present_.Sample(now, raw.key_present);
        key_not_present_.Sample(now, raw.key_not_present);
        lock_.Sample(now, raw.lock);
        lights_.Sample(now, raw.lights);
        button_.Sample(now, raw.button);
        key_present_hold_.Update(now, key_present_.State());
        key_not_present_hold_.Update(now, key_not_present_.State());
        lock_hold_.Update(now, lock_.State());
    }

    DebouncedInput key_present_{VEHICLE_DEBOUNCE_MS};
    DebouncedInput key_not_present_{VEHICLE_DEBOUNCE_MS};
    DebouncedInput lock_{VEHICLE_DEBOUNCE_MS};
    DebouncedInput lights_{VEHICLE_DEBOUNCE_MS};
    DebouncedInput button_{BUTTON_DEBOUNCE_MS};
    LineHold key_present_hold_{LINE_OFF_HOLD_MS};
    LineHold key_not_present_hold_{LINE_OFF_HOLD_MS};
    LineHold lock_hold_{LINE_OFF_HOLD_MS};
    ButtonFsm button_fsm_{DEFAULT_MIN_SHORT_MS, DEFAULT_LONG_PRESS_MS};
    ButtonEvent button_event_ = ButtonEvent::None;
    uint8_t debug_count_ = 0;
    bool debug_high_ = false;
    bool debug_edge_ = false;
};
} // namespace clarity::core
