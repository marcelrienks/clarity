#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace clarity::core
{
/// Two-point linear map from sender millivolts to a value in base units (bar or degrees C).
/// The result is held inside [value_low, value_high], so it never extrapolates past the sender's range.
struct LinearTransfer
{
    float mv_low;
    float mv_high;
    float value_low;
    float value_high;

    constexpr float Apply(float mv) const noexcept
    {
        if (mv_high == mv_low)
        {
            return value_low;
        }
        float t = (mv - mv_low) / (mv_high - mv_low);
        t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
        return value_low + t * (value_high - value_low);
    }
};

/// One point of a sender table: millivolts at the pin and the value it stands for.
struct TablePoint
{
    float mv;
    float value;
};

/// Piecewise-linear map through a table of points, for non-linear senders (NTC thermistors).
/// Points must be sorted by ascending mv; values may rise or fall. The result is held at the end
/// points, so it never extrapolates. The table is not owned and must outlive the transfer
/// (a `static constexpr` array). An empty table returns 0; a single point returns its value.
struct TableTransfer
{
    const TablePoint *points;
    size_t count;

    constexpr float Apply(float mv) const noexcept
    {
        if (points == nullptr || count == 0)
        {
            return 0.f;
        }
        if (count == 1 || mv <= points[0].mv)
        {
            return points[0].value;
        }
        if (mv >= points[count - 1].mv)
        {
            return points[count - 1].value;
        }
        size_t i = 1;
        while (points[i].mv < mv)
        {
            ++i;
        }
        const TablePoint &a = points[i - 1];
        const TablePoint &b = points[i];
        if (b.mv == a.mv)
        {
            return b.value;
        }
        return a.value + (mv - a.mv) / (b.mv - a.mv) * (b.value - a.value);
    }
};

/// Millivolts at the pin for a sender of resistance r_ohm to ground, behind a pull-up of
/// pullup_ohm to a supply of vref_mv.
constexpr float DividerMillivolts(float r_ohm, float pullup_ohm, float vref_mv) noexcept
{
    const float total = r_ohm + pullup_ohm;
    return total == 0.f ? 0.f : vref_mv * r_ohm / total;
}

/// Datasheet point of a resistive sender: value (for example degrees C) and resistance in ohms.
struct NtcPoint
{
    float value;
    float r_ohm;
};

/// Builds a TableTransfer table from datasheet points and the board divider (pull-up to vref).
/// Datasheet points may be in any order that is monotonic in resistance; the result is sorted by
/// ascending mv, as TableTransfer needs. For an NTC, hot points have low resistance and so low mv.
template <size_t N>
constexpr std::array<TablePoint, N> MakeNtcTable(const NtcPoint (&datasheet)[N], float pullup_ohm,
                                                 float vref_mv) noexcept
{
    std::array<TablePoint, N> out{};
    for (size_t i = 0; i < N; ++i)
    {
        out[i] = {DividerMillivolts(datasheet[i].r_ohm, pullup_ohm, vref_mv), datasheet[i].value};
    }
    // Insertion sort by mv: N is small and this runs at compile time
    for (size_t i = 1; i < N; ++i)
    {
        const TablePoint key = out[i];
        size_t j = i;
        while (j > 0 && out[j - 1].mv > key.mv)
        {
            out[j] = out[j - 1];
            --j;
        }
        out[j] = key;
    }
    return out;
}

/// The sender characteristic an AnalogChannel uses: a two-point line or a table.
class Transfer
{
  public:
    constexpr Transfer(LinearTransfer linear) noexcept : linear_(linear) // NOLINT(google-explicit-constructor)
    {
    }
    constexpr Transfer(TableTransfer table) noexcept
        : table_(table), use_table_(true) // NOLINT(google-explicit-constructor)
    {
    }

    constexpr float Apply(float mv) const noexcept
    {
        return use_table_ ? table_.Apply(mv) : linear_.Apply(mv);
    }

  private:
    LinearTransfer linear_{};
    TableTransfer table_{nullptr, 0};
    bool use_table_ = false;
};

/// Applied to the transferred value, in engineering units (Q-01): value * scale + offset
struct Calibration
{
    float offset = 0.f;
    float scale = 1.f;
};

/// Raw input limits. A window mean outside [mv_min, mv_max] means an open or shorted sender.
struct PlausibleRange
{
    uint16_t mv_min = 0;
    uint16_t mv_max = UINT16_MAX;
};

/// One analog sender: oversample, convert, calibrate, smooth, and judge plausibility.
/// Sample() takes millivolts as often as the caller likes. Readings are averaged over each
/// sample_ms window (oversampling), then fed to a first-order IIR filter. The first accepted
/// window seeds the filter. An implausible window leaves Value() at the last good value and
/// clears Plausible() until a plausible window arrives. Window timing uses unsigned
/// subtraction, so it is correct across the 32-bit millisecond wrap.
class AnalogChannel
{
  public:
    constexpr AnalogChannel(const Transfer &transfer, uint32_t sample_ms, PlausibleRange limits = {},
                            float filter_alpha = 0.25f) noexcept
        : transfer_(transfer), limits_(limits), sample_ms_(sample_ms), alpha_(filter_alpha)
    {
    }

    void Sample(uint32_t now, uint16_t millivolts) noexcept
    {
        updated_ = false;
        if (!started_)
        {
            started_ = true;
            window_start_ = now;
        }
        sum_ += millivolts;
        ++count_;
        if (now - window_start_ < sample_ms_)
        {
            return;
        }
        CloseWindow(now);
    }

    void SetCalibration(Calibration c) noexcept
    {
        calibration_ = c;
    }

    /// Changes the window length; takes effect from the current window
    void SetSampleMs(uint32_t sample_ms) noexcept
    {
        sample_ms_ = sample_ms;
    }

    /// Filtered value in base units; 0 until the first plausible window
    constexpr float Value() const noexcept
    {
        return value_;
    }

    /// False after an implausible window (open or short circuit) until a plausible one arrives
    constexpr bool Plausible() const noexcept
    {
        return plausible_;
    }

    /// True once a plausible window has produced a value
    constexpr bool HasValue() const noexcept
    {
        return has_value_;
    }

    /// True only for the Sample() call that closed a window
    constexpr bool Updated() const noexcept
    {
        return updated_;
    }

    /// Mean millivolts of the last closed window, for diagnostics
    constexpr float LastMillivolts() const noexcept
    {
        return last_mv_;
    }

  private:
    void CloseWindow(uint32_t now) noexcept
    {
        const float mv = static_cast<float>(sum_) / static_cast<float>(count_);
        sum_ = 0;
        count_ = 0;
        window_start_ = now;
        updated_ = true;
        last_mv_ = mv;

        if (mv < static_cast<float>(limits_.mv_min) || mv > static_cast<float>(limits_.mv_max))
        {
            plausible_ = false;
            return;
        }
        plausible_ = true;
        const float x = transfer_.Apply(mv) * calibration_.scale + calibration_.offset;
        if (!has_value_)
        {
            has_value_ = true;
            value_ = x;
        }
        else
        {
            value_ += alpha_ * (x - value_);
        }
    }

    Transfer transfer_;
    Calibration calibration_{};
    PlausibleRange limits_;
    uint32_t sample_ms_;
    float alpha_;
    uint32_t window_start_ = 0;
    uint32_t sum_ = 0;
    uint32_t count_ = 0;
    float value_ = 0.f;
    float last_mv_ = 0.f;
    bool started_ = false;
    bool has_value_ = false;
    bool plausible_ = true;
    bool updated_ = false;
};
} // namespace clarity::core
