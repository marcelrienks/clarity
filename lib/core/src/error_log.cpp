#include "clarity/core/error_log.h"

#include <cstdarg>
#include <cstdio>

namespace clarity::core
{
namespace
{
const ErrorInfo EMPTY_INFO{};
} // namespace

bool ErrorLog::Report(uint32_t now, ErrorLevel level, Fault fault, const char *source, const char *fmt, ...)
{
    ErrorInfo incoming;
    incoming.level = level;
    incoming.fault = fault;
    incoming.source = source;
    incoming.timestamp = now;
    incoming.serial = next_serial_++;
    if (next_serial_ == 0)
    {
        next_serial_ = 1;
    }
    if (fmt != nullptr)
    {
        va_list args;
        va_start(args, fmt);
        std::vsnprintf(incoming.message, ErrorInfo::MESSAGE_SIZE, fmt, args);
        va_end(args);
    }

    if (count_ == CAPACITY)
    {
        // Victim: lowest severity, then oldest. The first match in report order is the oldest of its level.
        size_t victim = 0;
        for (size_t i = 1; i < count_; ++i)
        {
            if (ring_[i].level < ring_[victim].level)
            {
                victim = i;
            }
        }
        if (incoming.level < ring_[victim].level)
        {
            return false;
        }
        RemoveAt(victim);
    }

    ring_[count_++] = incoming;
    ++revision_;
    return true;
}

const ErrorInfo &ErrorLog::At(size_t index) const noexcept
{
    return index < count_ ? ring_[index] : EMPTY_INFO;
}

size_t ErrorLog::Top() const noexcept
{
    size_t best = count_;
    for (size_t i = 0; i < count_; ++i)
    {
        // Strictly more severe wins, so on a tie the first in report order (the oldest) stays
        if (best == count_ || ring_[i].level > ring_[best].level)
        {
            best = i;
        }
    }
    return best;
}

void ErrorLog::MarkShown(uint32_t serial, uint32_t now) noexcept
{
    for (size_t i = 0; i < count_; ++i)
    {
        if (ring_[i].serial == serial)
        {
            if (!ring_[i].shown)
            {
                ring_[i].shown = true;
                ring_[i].shown_at = now;
            }
            return;
        }
    }
}

void ErrorLog::RemoveSerial(uint32_t serial) noexcept
{
    for (size_t i = 0; i < count_; ++i)
    {
        if (ring_[i].serial == serial)
        {
            RemoveAt(i);
            ++revision_;
            return;
        }
    }
}

void ErrorLog::Clear() noexcept
{
    if (count_ == 0)
    {
        return;
    }
    count_ = 0;
    ++revision_;
}

void ErrorLog::Expire(uint32_t now) noexcept
{
    bool removed = false;
    size_t i = 0;
    while (i < count_)
    {
        const ErrorInfo &entry = ring_[i];
        uint32_t limit = 0; // 0: never
        if (entry.level == ErrorLevel::Warning)
        {
            limit = WARNING_EXPIRY_MS;
        }
        else if (entry.level == ErrorLevel::Error)
        {
            limit = ERROR_EXPIRY_MS;
        }
        if (entry.shown && limit != 0 && static_cast<uint32_t>(now - entry.shown_at) >= limit)
        {
            RemoveAt(i);
            removed = true;
        }
        else
        {
            ++i;
        }
    }
    if (removed)
    {
        ++revision_;
    }
}

void ErrorLog::RemoveAt(size_t index) noexcept
{
    for (size_t i = index + 1; i < count_; ++i)
    {
        ring_[i - 1] = ring_[i];
    }
    --count_;
}
} // namespace clarity::core
