#pragma once

/**
 * @file logging.h
 * @brief `log_t`: test log lines with a `[T]` prefix, independent of CORE_DEBUG_LEVEL
 *
 * The Wokwi scenarios wait on these lines. They are compiled in only with TEST_LOGS, so a build can print them
 * with CORE_DEBUG_LEVEL=0. The standard ESP32 macros (log_e, log_w, log_i, log_d, log_v) are unchanged and follow
 * CORE_DEBUG_LEVEL.
 *
 * Builds: `debug-local` has CORE_DEBUG_LEVEL=5 and TEST_LOGS, the `test-wokwi*` envs CORE_DEBUG_LEVEL=0 and
 * TEST_LOGS, `release` neither.
 *
 * `log_t` takes only a constant from utilities/test_events.h (enforced by tools/check_test_events.py). Output is
 * `[T] message`. A message repeated back to back is printed once, then every 25th repeat with its count, and a
 * total when a different message follows.
 */

#include <esp32-hal-log.h>

#ifdef TEST_LOGS
void log_t_impl(const char *format, ...);
    #define log_t(format, ...) log_t_impl(format, ##__VA_ARGS__)
#else
    #define log_t(format, ...) ((void)0)
#endif

#include "utilities/test_events.h"
