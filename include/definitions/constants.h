#pragma once

/**
 * @file definitions/constants.h
 * @brief Centralized constants to replace magic strings and values
 *
 * This file contains various categories of constants used throughout the application
 * to improve maintainability, reduce magic strings, and ensure consistency.
 */

#include <cstddef>
#include <cstdint>

namespace clarity
{

/**
 * @brief Panel names used throughout the system
 */
namespace panel_names
{
static constexpr const char *OIL = "OemOilPanel";
static constexpr const char *CONFIG = "ConfigPanel";
static constexpr const char *ERROR = "ErrorPanel";
static constexpr const char *KEY = "KeyPanel";
static constexpr const char *LOCK = "LockPanel";
static constexpr const char *SPLASH = "SplashPanel";
} // namespace panel_names

namespace ui_constants
{
static constexpr const char *APP_NAME = "Clarity";
static constexpr const char *GAUGE_LOW_LABEL = "L";
static constexpr const char *GAUGE_HIGH_LABEL = "H";
} // namespace ui_constants

namespace ui_strings
{
namespace menu_labels
{
static constexpr const char *EXIT = "Exit";
static constexpr const char *BACK = "Back";
static constexpr const char *CONFIGURATION = "Configuration";
static constexpr const char *ABOUT = "About";
} // namespace menu_labels

namespace hint_text
{
static constexpr const char *SHORT_LONG_PRESS = "Short: Next | Long: Select";
/// The hint of the Key and Lock panels: what a short and a long press do (requirements 3.3 item 6)
static constexpr const char *KEY_LOCK_NOTIFICATION = "short: hide, long: all";
} // namespace hint_text

namespace config_ui
{
/// The Config screen in view mode: the card's title and hint
static constexpr const char *VIEW_LABEL = "SETTINGS";
static constexpr const char *VIEW_HINT = "long: open";
static constexpr const char *SELECTED_MENU_PREFIX = "> ";
static constexpr const char *UNSELECTED_MENU_PREFIX = "  ";
} // namespace config_ui

namespace error_ui
{
static constexpr const char *SINGLE_ERROR_COUNT = "1/1";
static constexpr const char *DEFAULT_ERROR_LEVEL = "ERROR";
static constexpr const char *DEFAULT_ERROR_SOURCE = "System";
static constexpr const char *LOADING_ERRORS_MESSAGE = "Loading errors...";
static constexpr const char *NAVIGATION_INSTRUCTIONS = "short: next, long: all";

// Error level text
static constexpr const char *LEVEL_CRITICAL = "CRIT";
static constexpr const char *LEVEL_ERROR = "ERR";
static constexpr const char *LEVEL_WARNING = "WARN";
static constexpr const char *LEVEL_UNKNOWN = "UNKN";
} // namespace error_ui
} // namespace ui_strings

namespace timing_constants
{
// Splash panel specific
namespace splash
{
static constexpr uint32_t DISPLAY_TIME_MS = 500;
static constexpr uint32_t DELAY_TIME_MS = 200;
} // namespace splash
} // namespace timing_constants

namespace sensor_constants
{
// Component Display Scale Constants
// These define the internal scale ranges used by gauge components
static constexpr int32_t PRESSURE_DISPLAY_SCALE_MIN = 0;      // Pressure gauge minimum scale value
static constexpr int32_t PRESSURE_DISPLAY_SCALE_MAX = 60;     // Pressure gauge maximum scale value (represents 6.0 Bar)
static constexpr int32_t TEMPERATURE_DISPLAY_SCALE_MIN = 0;   // Temperature gauge minimum scale value
static constexpr int32_t TEMPERATURE_DISPLAY_SCALE_MAX = 120; // Temperature gauge maximum scale value (120°C)
} // namespace sensor_constants

} // namespace clarity
