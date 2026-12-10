#pragma once

#include <cstdint>

namespace clarity::core
{
/// Every screen the device can show. New values are appended. Readout to LapTimer are the v2.1 screens: they are in
/// the screen order (screen_set.h) and loaded only once their panel exists (IMPLEMENTED there)
enum class PanelId : uint8_t
{
    Splash,
    Oil,
    Config,
    Error,
    Key,
    Lock,
    Readout,
    Pressure,
    Temperature,
    WarmUp,
    Session,
    Stopwatch,
    LapTimer
};

/// Colour themes. Error is applied only while the error panel is shown
enum class ThemeId : uint8_t
{
    Day,
    Night,
    Error
};

/// What the key panel shows
enum class KeyState : uint8_t
{
    Inactive,
    Present,
    NotPresent
};

/// Ordered by severity: a higher value is more severe
enum class ErrorLevel : uint8_t
{
    Warning,
    Error,
    Critical
};

/// A completed button press, delivered once
enum class ButtonEvent : uint8_t
{
    None,
    Short,
    Long
};

/// What a panel asks the screen manager to do after a button event, applied on its next Apply()
enum class NavIntent : uint8_t
{
    None,
    OpenConfig,
    ExitConfig,
    ClearErrors
};

/// Machine-readable cause of a user-visible fault
enum class Fault : uint16_t
{
    NvsWriteFailed,
    NvsUnavailable, ///< nvs_flash_init() failed (or its recovery erase did): settings run on defaults and are not saved
                    ///< (Q-20)
    SensorImplausible,
    DebugTest,
    UnexpectedReset, ///< The previous run ended in a panic or a watchdog reset
    Unclassified     ///< Reported through ReportError(), which names no fault
};

/// Latest oil readings in base units (bar, degrees Celsius), as the app hands them to the panels. A reading is
/// valid once its sensor has produced a plausible window; until then the flag is false and the value is 0.
struct OilReadings
{
    bool has_pressure = false;
    float pressure_bar = 0.f;
    bool has_temperature = false;
    float temperature_c = 0.f;
};

constexpr const char *ToString(PanelId id)
{
    switch (id)
    {
        case PanelId::Splash:
            return "Splash";
        case PanelId::Oil:
            return "Oil";
        case PanelId::Config:
            return "Config";
        case PanelId::Error:
            return "Error";
        case PanelId::Key:
            return "Key";
        case PanelId::Lock:
            return "Lock";
        case PanelId::Readout:
            return "Readout";
        case PanelId::Pressure:
            return "Pressure";
        case PanelId::Temperature:
            return "Temperature";
        case PanelId::WarmUp:
            return "WarmUp";
        case PanelId::Session:
            return "Session";
        case PanelId::Stopwatch:
            return "Stopwatch";
        case PanelId::LapTimer:
            return "LapTimer";
    }
    return "Unknown";
}

constexpr const char *ToString(ThemeId id)
{
    switch (id)
    {
        case ThemeId::Day:
            return "Day";
        case ThemeId::Night:
            return "Night";
        case ThemeId::Error:
            return "Error";
    }
    return "Unknown";
}

constexpr const char *ToString(KeyState state)
{
    switch (state)
    {
        case KeyState::Inactive:
            return "Inactive";
        case KeyState::Present:
            return "Present";
        case KeyState::NotPresent:
            return "NotPresent";
    }
    return "Unknown";
}

constexpr const char *ToString(ErrorLevel level)
{
    switch (level)
    {
        case ErrorLevel::Warning:
            return "Warning";
        case ErrorLevel::Error:
            return "Error";
        case ErrorLevel::Critical:
            return "Critical";
    }
    return "Unknown";
}

constexpr const char *ToString(ButtonEvent event)
{
    switch (event)
    {
        case ButtonEvent::None:
            return "None";
        case ButtonEvent::Short:
            return "Short";
        case ButtonEvent::Long:
            return "Long";
    }
    return "Unknown";
}

constexpr const char *ToString(NavIntent intent)
{
    switch (intent)
    {
        case NavIntent::None:
            return "None";
        case NavIntent::OpenConfig:
            return "OpenConfig";
        case NavIntent::ExitConfig:
            return "ExitConfig";
        case NavIntent::ClearErrors:
            return "ClearErrors";
    }
    return "Unknown";
}

constexpr const char *ToString(Fault fault)
{
    switch (fault)
    {
        case Fault::NvsWriteFailed:
            return "NvsWriteFailed";
        case Fault::NvsUnavailable:
            return "NvsUnavailable";
        case Fault::SensorImplausible:
            return "SensorImplausible";
        case Fault::DebugTest:
            return "DebugTest";
        case Fault::UnexpectedReset:
            return "UnexpectedReset";
        case Fault::Unclassified:
            return "Unclassified";
    }
    return "Unknown";
}
} // namespace clarity::core
