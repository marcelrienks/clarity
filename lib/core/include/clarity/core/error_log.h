#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "clarity/core/types.h"

#if defined(__GNUC__)
    #define CLARITY_PRINTF_LIKE(fmt_index, first_arg) __attribute__((format(printf, fmt_index, first_arg)))
#else
    #define CLARITY_PRINTF_LIKE(fmt_index, first_arg)
#endif

namespace clarity::core
{
struct ErrorInfo
{
    static constexpr size_t MESSAGE_SIZE = 128;

    ErrorLevel level = ErrorLevel::Warning;
    Fault fault = Fault::DebugTest;
    const char *source = "";         ///< String literal naming the reporter
    char message[MESSAGE_SIZE] = {}; ///< Formatted detail, always terminated
    uint32_t timestamp = 0;          ///< Caller's millisecond clock at report time
    uint32_t serial = 0;             ///< Unique per report, never 0: tells two entries apart (Q-58)
    uint32_t shown_at = 0;           ///< Clock when the entry first showed; meaningful only once `shown`
    bool shown = false;              ///< Set by MarkShown(). Separate from shown_at, because a clock of 0 is valid
};

/// Bounded list of user-visible faults, in report order.
/// Time is passed in, so the log has no clock and is host-testable.
class ErrorLog
{
  public:
    static constexpr size_t CAPACITY = 10;
    static constexpr uint32_t WARNING_EXPIRY_MS = 3000; ///< Q-56, counted from the first time the entry shows
    static constexpr uint32_t ERROR_EXPIRY_MS = 5000;   ///< Q-56. A critical entry never expires

    /// Adds an entry; it expires only after it has shown (MarkShown). When full, the least important entry is dropped:
    /// lowest severity, then oldest. The new entry takes part in that choice, so a warning is rejected
    /// by a log full of errors. Returns false in that case. printf-style detail; fmt may be null.
    bool Report(uint32_t now, ErrorLevel level, Fault fault, const char *source, const char *fmt = nullptr, ...)
        CLARITY_PRINTF_LIKE(6, 7);

    bool HasActive() const noexcept
    {
        return count_ > 0;
    }

    size_t Count() const noexcept
    {
        return count_;
    }

    /// An out-of-range index returns an empty entry
    const ErrorInfo &At(size_t index) const noexcept;

    /// The entry to show: the most severe, then the oldest; Count() when the log is empty
    size_t Top() const noexcept;

    /// Records when the entry with this serial first showed. Later calls and unknown serials are ignored
    void MarkShown(uint32_t serial, uint32_t now) noexcept;

    /// A press: removes the entry with this serial, at any level (Q-57). An unknown serial is ignored
    void RemoveSerial(uint32_t serial) noexcept;

    void Clear() noexcept;

    /// Removes shown warnings and errors whose time has passed. Entries not shown yet and critical entries stay
    void Expire(uint32_t now) noexcept;

    /// Changes whenever the list contents change, so views redraw only when needed
    uint32_t Revision() const noexcept
    {
        return revision_;
    }

  private:
    void RemoveAt(size_t index) noexcept;

    std::array<ErrorInfo, CAPACITY> ring_{};
    uint8_t count_ = 0;
    uint32_t next_serial_ = 1;
    uint32_t revision_ = 0;
};
} // namespace clarity::core
