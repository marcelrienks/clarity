#pragma once

#include <Arduino.h>

#include "clarity/core/error_log.h"
#include "utilities/logging.h"

namespace clarity
{

/// Reports an unclassified fault into the application's ErrorLog (owned by App) and logs it. The `[T]` line is
/// matched by the Wokwi error scenarios
inline void ReportError(core::ErrorLog &log, core::ErrorLevel level, core::Fault fault, const char *source,
                        const char *message)
{
    log.Report(millis(), level, fault, source, "%s", message);

    [[maybe_unused]] const char *level_str = (level == core::ErrorLevel::Warning) ? "WARNING"
                                             : (level == core::ErrorLevel::Error) ? "ERROR"
                                                                                  : "CRITICAL";
    log_e("[%s] %s: %s", level_str, source, message);
    log_t(test_events::ERROR_REPORTED, level_str);
}

/// As above for a fault with no specific code
inline void ReportError(core::ErrorLog &log, core::ErrorLevel level, const char *source, const char *message)
{
    ReportError(log, level, core::Fault::Unclassified, source, message);
}

} // namespace clarity
