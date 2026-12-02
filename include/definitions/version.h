#pragma once

namespace clarity
{

/// Build identification (B-06, H-10). CLARITY_VERSION comes from `git describe` via tools/version.py
#ifndef CLARITY_VERSION
    #define CLARITY_VERSION "unknown"
#endif

namespace build_info
{
static constexpr const char *VERSION = CLARITY_VERSION;

#if defined(WOKWI_EMULATOR)
static constexpr const char *TYPE = "wokwi";
#elif defined(CLARITY_DEBUG)
static constexpr const char *TYPE = "debug";
#else
static constexpr const char *TYPE = "release";
#endif
} // namespace build_info

} // namespace clarity
