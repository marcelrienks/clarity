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

/*============================================================================*/
/*                           CONSTANT NAMESPACES                             */
/*============================================================================*/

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

/*============================================================================*/
/*                            DATA CONSTANTS                                 */
/*============================================================================*/

namespace data_constants
{
namespace error_info
{
static constexpr size_t MAX_MESSAGE_LENGTH = 128;
}
} // namespace data_constants

/*============================================================================*/
/*                              UI CONSTANTS                                 */
/*============================================================================*/

namespace ui_constants
{
static constexpr const char *APP_NAME = "Clarity";
static constexpr const char *GAUGE_LOW_LABEL = "L";
static constexpr const char *GAUGE_HIGH_LABEL = "H";
} // namespace ui_constants

namespace ui_strings
{
// ========== Config Panel Action Types ==========
namespace action_types
{
static constexpr const char *ENTER_SECTION = "enter_section";
static constexpr const char *TOGGLE_BOOLEAN = "toggle_boolean";
static constexpr const char *SHOW_OPTIONS = "show_options";
static constexpr const char *SET_CONFIG_VALUE = "set_config_value";
static constexpr const char *BACK = "back";
static constexpr const char *NONE = "none";
static constexpr const char *PANEL_EXIT = "panel_exit";
static constexpr const char *PANEL_LOAD = "panel_load";
static constexpr const char *SUBMENU = "submenu";
} // namespace action_types

// ========== Button Action Strings ==========
namespace button_action_strings
{
static constexpr const char *SHORT_PRESS = "SHORT_PRESS";
static constexpr const char *LONG_PRESS = "LONG_PRESS";
static constexpr const char *NONE = "NONE";
static constexpr const char *SHORT = "SHORT";
static constexpr const char *LONG = "LONG";
} // namespace button_action_strings

// ========== Menu Labels ==========
namespace menu_labels
{
static constexpr const char *EXIT = "Exit";
static constexpr const char *BACK = "Back";
static constexpr const char *CONFIGURATION = "Configuration";
} // namespace menu_labels

// ========== Default Hint Text ==========
namespace hint_text
{
static constexpr const char *SHORT_LONG_PRESS = "Short: Next | Long: Select";
}

// ========== Config Component UI Text ==========
namespace config_ui
{
static constexpr const char *CURRENT_LABEL_PREFIX = "Current: ";
static constexpr const char *SELECTED_MENU_PREFIX = "> ";
static constexpr const char *UNSELECTED_MENU_PREFIX = "  ";
static constexpr const char *UNIT_SEPARATOR = " ";
static constexpr const char *ACTION_TYPE_NONE = "none";
static constexpr const char *EMPTY_PARAM = "";
} // namespace config_ui

// ========== Error Component UI Text ==========
namespace error_ui
{
static constexpr const char *SINGLE_ERROR_COUNT = "1/1";
static constexpr const char *DEFAULT_ERROR_LEVEL = "ERROR";
static constexpr const char *DEFAULT_ERROR_SOURCE = "System";
static constexpr const char *LOADING_ERRORS_MESSAGE = "Loading errors...";
static constexpr const char *LOADING_NAVIGATION = "Loading...";
static constexpr const char *NAVIGATION_INSTRUCTIONS = "short: next, long: exit";

// Error level text
static constexpr const char *LEVEL_CRITICAL = "CRIT";
static constexpr const char *LEVEL_ERROR = "ERR";
static constexpr const char *LEVEL_WARNING = "WARN";
static constexpr const char *LEVEL_UNKNOWN = "UNKN";
} // namespace error_ui
} // namespace ui_strings

/*============================================================================*/
/*                       CONFIGURATION CONSTANTS                             */
/*============================================================================*/

namespace config_constants
{
// Units
namespace units
{
static constexpr const char *MILLISECONDS = "ms";
static constexpr const char *PSI = "psi";
static constexpr const char *BAR = "bar";
static constexpr const char *PERCENT = "%";

// Unit strings for logic comparisons
static constexpr const char *PSI_UPPER = "PSI";
static constexpr const char *KPA_UPPER = "kPa";
static constexpr const char *BAR_UPPER = "Bar";
static constexpr const char *FAHRENHEIT = "F";
static constexpr const char *CELSIUS = "C";
} // namespace units

// Default Values
namespace defaults
{
static constexpr const char *DEFAULT_PRESSURE_UNIT = "Bar";
static constexpr const char *DEFAULT_TEMPERATURE_UNIT = "C";
} // namespace defaults
} // namespace config_constants

/*============================================================================*/
/*                            TIMING CONSTANTS                               */
/*============================================================================*/

namespace timing_constants
{
// Splash panel specific
namespace splash
{
static constexpr uint32_t DISPLAY_TIME_MS = 500;
static constexpr uint32_t DELAY_TIME_MS = 200;
} // namespace splash
} // namespace timing_constants

/*============================================================================*/
/*                            SENSOR CONSTANTS                               */
/*============================================================================*/

namespace sensor_constants
{
// Base pressure values (Bar)
static constexpr int32_t PRESSURE_MIN_BAR = 0;  // 0 Bar minimum
static constexpr int32_t PRESSURE_MAX_BAR = 10; // 10 Bar maximum

// Component Display Scale Constants
// These define the internal scale ranges used by gauge components
static constexpr int32_t PRESSURE_DISPLAY_SCALE_MIN = 0;      // Pressure gauge minimum scale value
static constexpr int32_t PRESSURE_DISPLAY_SCALE_MAX = 60;     // Pressure gauge maximum scale value (represents 6.0 Bar)
static constexpr int32_t TEMPERATURE_DISPLAY_SCALE_MIN = 0;   // Temperature gauge minimum scale value
static constexpr int32_t TEMPERATURE_DISPLAY_SCALE_MAX = 120; // Temperature gauge maximum scale value (120°C)

// Base temperature values (Celsius)
static constexpr int32_t TEMPERATURE_MIN_CELSIUS = 0;   // 0°C minimum
static constexpr int32_t TEMPERATURE_MAX_CELSIUS = 120; // 120°C maximum for oil temp
} // namespace sensor_constants
/*============================================================================*/
/*                           HARDWARE CONSTANTS                              */
/*============================================================================*/

namespace hardware_constants
{
// ========== Display Hardware Constants ==========
namespace display
{
static constexpr int SCREEN_WIDTH = 240;
static constexpr int SCREEN_HEIGHT = 240;
static constexpr int SCREEN_OFFSET_X = 0;
static constexpr int SCREEN_OFFSET_Y = 0;
static constexpr bool SCREEN_RGB_ORDER = false;
static constexpr int SCREEN_DEFAULT_BRIGHTNESS = 100;
} // namespace display

// ========== SPI Configuration Constants ==========
namespace spi
{
static constexpr int SPI_HOST_VALUE = 2; // SPI2_HOST value
static constexpr int SCLK_PIN = 18;
static constexpr int MOSI_PIN = 23;
static constexpr int MISO_PIN = -1;
static constexpr int DC_PIN = 16;
static constexpr int CS_PIN = 22;
static constexpr int RST_PIN = 4;
static constexpr int BL_PIN = 3;
static constexpr int BUZZER_PIN = -1;
} // namespace spi
} // namespace hardware_constants
