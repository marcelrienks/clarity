#pragma once

namespace clarity
{

/**
 * @file test_events.h
 * @brief Every [T] string the Wokwi scenarios can depend on, defined once.
 *
 * @details Each constant is the printf format of one log_t() call. A scenario `wait-serial` string must be
 * printable by one of these formats; tools/check_test_events.py enforces it, and that log_t() is only called with
 * a constant from this file. Change a string here and in the scenario in the same commit.
 */

namespace test_events
{

// App
inline constexpr char SYSTEM_READY[] = "System ready";
inline constexpr char TEST_FORCED_INIT_FAILURE[] = "Test: forced init failure";
inline constexpr char FATAL_RESTARTING[] = "Fatal: restarting";
inline constexpr char FATAL_STAYING[] = "Fatal: staying on the fault screen";
inline constexpr char SETTINGS_APPLIED[] = "Settings: applied";
inline constexpr char INVALID_STORED_SETTING_REPLACED_BY_DEFAULT[] = "Invalid stored setting replaced by default";
inline constexpr char TEST_DEBUG_ERRORS_REPORTED[] = "Test: debug errors reported";
inline constexpr char TEST_ERROR_INJECTION_ARMED[] = "Test error injection armed";
inline constexpr char TEST_INTERRUPTING_SPLASH_MID_FADE_IN[] = "Test: interrupting splash mid fade-in";
inline constexpr char ERROR_REPORTED[] = "Error reported: %s";

// Button and navigation
inline constexpr char BUTTON_SHORT[] = "Button: short";
inline constexpr char BUTTON_LONG[] = "Button: long";
inline constexpr char BUTTON_CANCELLED[] = "Button: cancelled";
inline constexpr char SCREEN_NEXT[] = "Screen: next";
inline constexpr char SCREEN_ACTIVE[] = "Screen: active";
inline constexpr char SCREEN_VIEW[] = "Screen: view";
inline constexpr char SCREEN_NO_ACTIONS[] = "Screen: no actions";
// Mode ring state, logged whether or not it is drawn (the Wokwi builds leave it undrawn: CLARITY_TEST_NO_MODE_RING)
inline constexpr char MODE_RING_ACTIVE[] = "Mode ring: active";
inline constexpr char MODE_RING_OFF[] = "Mode ring: off";
inline constexpr char MODE_RING_FLASH[] = "Mode ring: flash";
inline constexpr char MODE_RING_FLASH_ENDED[] = "Mode ring: flash ended";
inline constexpr char OVERRIDE_DISMISSED[] = "Override dismissed: %s";
inline constexpr char NOTIFICATIONS_DISMISSED_ALL[] = "Notifications: dismissed all";
inline constexpr char SPLASH_SKIPPED[] = "Splash: skipped";
inline constexpr char PANEL_TRANSITION_REQUESTED[] = "Panel transition requested: %s";
inline constexpr char PANEL_LOADED[] = "Panel loaded: %s";
inline constexpr char OVERRIDE_ERROR[] = "Override: error";
inline constexpr char OVERRIDE_KEY_PRESENT[] = "Override: key present";
inline constexpr char OVERRIDE_KEY_NOT_PRESENT[] = "Override: key not present";
inline constexpr char OVERRIDE_LOCK[] = "Override: lock";
inline constexpr char OVERRIDE_CLEARED_KEY_PRESENT[] = "Override cleared: key present";
inline constexpr char OVERRIDE_CLEARED_KEY_NOT_PRESENT[] = "Override cleared: key not present";
inline constexpr char OVERRIDE_CLEARED_LOCK[] = "Override cleared: lock";
inline constexpr char RESTORE_OVERRIDE_STILL_ACTIVE[] = "Restore: override still active";
inline constexpr char RESTORE_TO[] = "Restore: %s";
inline constexpr char LIGHTS_ON[] = "Lights: on";
inline constexpr char LIGHTS_OFF[] = "Lights: off";
inline constexpr char THEME_APPLIED[] = "Theme applied: %s";
inline constexpr char KEY_ICON_GREEN[] = "Key icon: green";
inline constexpr char KEY_ICON_RED[] = "Key icon: red";

// Config panel
inline constexpr char CONFIGPANEL_OPTION_HIGHLIGHTED[] = "ConfigPanel: %s option highlighted";
inline constexpr char CONFIGPANEL_SECTION_MENU_LOADED[] = "ConfigPanel: Section %s menu loaded";
inline constexpr char CONFIGPANEL_OPTIONS_MENU_FOR_LOADED[] = "ConfigPanel: Options menu for %s loaded";
inline constexpr char CONFIGPANEL_ABOUT_LOADED[] = "ConfigPanel: About loaded";
inline constexpr char CONFIGPANEL_RETURNED_TO_SECTION_MENU[] = "ConfigPanel: Returned to section %s menu";
inline constexpr char CONFIGPANEL_EXECUTING_EXIT_FUNCTION[] = "ConfigPanel: Executing exit function";
inline constexpr char CONFIGPANEL_APPLYING_SETTING[] = "ConfigPanel: Applying %s setting %s";

// Error panel
inline constexpr char ERRORPANEL_SHORT_PRESS[] = "ErrorPanel: short press, %zu active";
inline constexpr char ERRORPANEL_LONG_PRESS[] = "ErrorPanel: long press, clearing all";

// Sensors
inline constexpr char SENSOR_SETTINGS_APPLIED[] = "Sensor settings applied: pressure %s %ums, temperature %s %ums";
inline constexpr char PRESSURE_READING_BAR[] = "Pressure reading: %.1f bar";
inline constexpr char TEMPERATURE_READING_C[] = "Temperature reading: %d C";

} // namespace test_events

} // namespace clarity
