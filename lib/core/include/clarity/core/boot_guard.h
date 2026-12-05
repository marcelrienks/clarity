#pragma once

#include <cstdint>

namespace clarity::core
{
/// How the last reset happened, reduced to what the guard needs. The app maps `esp_reset_reason_t` to it.
enum class ResetClass : uint8_t
{
    PowerOn,    ///< Power cycle: the counters start again
    Unexpected, ///< Panic or watchdog: the firmware did not ask for it
    Other,      ///< Software restart, brownout, external pin and the rest
};

/// Counts consecutive failed starts, so a boot loop or a crash loop ends on the fault screen instead of
/// restarting for ever (Q-19).
///
/// A start is failed when init fails (`OnInitFailure()`), or when the device resets unexpectedly before it has
/// run for STABLE_UPTIME_MS (`OnBoot()`). After STABLE_UPTIME_MS of uptime the count returns to zero
/// (`OnTick()`), so a crash after a long good run is not a failed start and does not count.
///
/// The struct is plain data with no initialisers, so it can sit in RTC memory (`RTC_NOINIT_ATTR`), which survives
/// every reset except a power cycle. `magic` tells a valid state from the random content after power-up.
struct BootGuard
{
    static constexpr uint32_t MAGIC = 0xC1A71F01;
    static constexpr uint32_t MAX_FAILED_STARTS = 3;
    static constexpr uint32_t STABLE_UPTIME_MS = 30000;

    uint32_t magic;
    uint32_t failed_starts; ///< consecutive failed starts
    uint32_t unexpected;    ///< panic and watchdog resets since power-on, for the warning shown after a reset
    uint32_t stable;        ///< 1 once this run has been up for STABLE_UPTIME_MS

    /// First call of a run. Resets the state on a power cycle or when it is not valid; counts an unexpected reset
    /// as a failed start when the previous run never became stable. Returns true when the limit is reached and
    /// the device must stay on the fault screen.
    bool OnBoot(ResetClass reset) noexcept
    {
        if (reset == ResetClass::PowerOn || magic != MAGIC)
        {
            magic = MAGIC;
            failed_starts = 0;
            unexpected = 0;
            stable = 1; // nothing earlier to count as a failed start
        }
        const bool previous_unstable = stable == 0;
        if (reset == ResetClass::Unexpected)
        {
            ++unexpected;
            if (previous_unstable)
            {
                ++failed_starts;
            }
        }
        stable = 0;
        return failed_starts >= MAX_FAILED_STARTS;
    }

    /// Init failed this run. Returns true when the device should restart, false when it has reached the limit and
    /// stays on the fault screen.
    bool OnInitFailure() noexcept
    {
        if (failed_starts < MAX_FAILED_STARTS)
        {
            ++failed_starts;
        }
        return failed_starts < MAX_FAILED_STARTS;
    }

    /// Call every pass with the uptime in ms. Returns true on the pass that ends the count.
    bool OnTick(uint32_t uptime_ms) noexcept
    {
        if (stable != 0 || uptime_ms < STABLE_UPTIME_MS)
        {
            return false;
        }
        stable = 1;
        failed_starts = 0;
        return true;
    }
};
} // namespace clarity::core
