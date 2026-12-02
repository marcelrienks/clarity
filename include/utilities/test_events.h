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

inline constexpr char TEST_FORCING_SERVICE_INITIALIZATION_FAILURE[] = "Test: forcing service initialization failure";
inline constexpr char SYSTEM_READY[] = "System ready";
inline constexpr char SERVICE_INITIALIZATION_FAILED_RESTARTING[] = "Service initialization failed - restarting";
inline constexpr char BOOT_LOOP_GUARD_STAYING_IN_FATAL_STATE[] = "Boot loop guard - staying in fatal state";
inline constexpr char LONG_PRESS_TRIGGERED_DURING_HOLD[] = "Long press triggered during hold";
inline constexpr char SETTINGS_CHANGED_APPLYING[] = "Settings changed - applying";
inline constexpr char ERRORACTIVATE_DEBUG_ERROR_BUTTON_PRESSED_GENERATING_TEST_ERR[] =
    "ErrorActivate() - Debug error button pressed, generating test errors";
inline constexpr char DEBUG_ERRORS_GENERATED_1_WARNING_1_ERROR_1_CRITICAL_ERROR_PA[] =
    "Debug errors generated: 1 WARNING, 1 ERROR, 1 CRITICAL - error panel will load automatically";
inline constexpr char INVALID_STORED_SETTING_REPLACED_BY_DEFAULT[] = "Invalid stored setting replaced by default";
inline constexpr char CONFIGPANEL_OPTION_HIGHLIGHTED[] = "ConfigPanel: %s option highlighted";
inline constexpr char CONFIGPANEL_ENTERING_SECTION[] = "ConfigPanel: Entering section %s";
inline constexpr char CONFIGPANEL_SECTION_MENU_LOADED[] = "ConfigPanel: Section %s menu loaded";
inline constexpr char CONFIGPANEL_OPTIONS_MENU_FOR_LOADED[] = "ConfigPanel: Options menu for %s loaded";
inline constexpr char CONFIGPANEL_ABOUT_LOADED[] = "ConfigPanel: About loaded";
inline constexpr char CONFIGPANEL_RETURNED_TO_SECTION_MENU[] = "ConfigPanel: Returned to section %s menu";
inline constexpr char CONFIGPANEL_EXECUTING_EXIT_FUNCTION[] = "ConfigPanel: Executing exit function";
inline constexpr char CONFIGPANEL_APPLYING_SETTING[] = "ConfigPanel: Applying %s setting %s";
inline constexpr char ERRORPANEL_HANDLESHORTPRESS_MANUAL_CYCLING_TO_NEXT_ERROR[] =
    "ErrorPanel::HandleShortPress() - Manual cycling to next error";
inline constexpr char ERRORPANEL_HANDLESHORTPRESS_CURRENT_ERROR_INDEX[] =
    "ErrorPanel::HandleShortPress() - Current error index: %zu/%zu";
inline constexpr char ERRORPANEL_HANDLESHORTPRESS_ADVANCING_TO_NEXT_ERROR[] =
    "ErrorPanel::HandleShortPress() - Advancing to next error";
inline constexpr char ERRORPANEL_LONG_PRESS_CLEARING_ALL_ERRORS_AND_EXITING_PANEL[] =
    "ErrorPanel: Long press - clearing all errors and exiting panel";
inline constexpr char KEY_ICON_COLOR_SET_TO_GREEN[] = "Key icon color set to GREEN";
inline constexpr char KEY_ICON_COLOR_SET_TO_RED[] = "Key icon color set to RED";
inline constexpr char SENSOR_SETTINGS_UPDATED_PRESSURE_MS_TEMP_MS[] =
    "Sensor settings updated - Pressure: %s %ums, Temp: %s %ums";
inline constexpr char TEST_INTERRUPTING_SPLASH_MID_FADE_IN[] = "Test: interrupting splash mid fade-in";
inline constexpr char SPLASHPANEL_SHORT_PRESS_SKIPPING_TO_TARGET_PANEL[] =
    "SplashPanel short press - skipping to target panel";
inline constexpr char PRESSURE_READING_BAR[] = "Pressure reading: %.1f bar";
inline constexpr char TEMPERATURE_READING_C[] = "Temperature reading: %d C";
inline constexpr char KEYPRESENTDEACTIVATE_CHECKING_FOR_RESTORATION[] =
    "KeyPresentDeactivate() - Checking for restoration";
inline constexpr char KEYNOTPRESENTDEACTIVATE_CHECKING_FOR_RESTORATION[] =
    "KeyNotPresentDeactivate() - Checking for restoration";
inline constexpr char LOCKDISENGAGEDACTIVATE_CHECKING_FOR_RESTORATION[] =
    "LockDisengagedActivate() - Checking for restoration";
inline constexpr char SHORTPRESSACTIVATE_EXECUTING_SHORT_PRESS_ACTION[] =
    "ShortPressActivate() - Executing short press action";
inline constexpr char HANDLESHORTPRESS_CALLED[] = "HandleShortPress() called";
inline constexpr char LONGPRESSACTIVATE_EXECUTING_LONG_PRESS_ACTION[] =
    "LongPressActivate() - Executing long press action";
inline constexpr char HANDLELONGPRESS_CALLED[] = "HandleLongPress() called";
inline constexpr char ERROROCCURREDACTIVATE_LOADING_ERROR_PANEL[] = "ErrorOccurredActivate() - Loading ERROR panel";
inline constexpr char PANEL_TRANSITION_REQUESTED[] = "Panel transition requested: %s";
inline constexpr char LOADPANEL_CALLED_FOR[] = "LoadPanel() called for: %s";
inline constexpr char LOCKENGAGEDACTIVATE_LOADING_LOCK_PANEL[] = "LockEngagedActivate() - Loading LOCK panel";
inline constexpr char CHECKRESTORATION_CALLED[] = "CheckRestoration() called";
inline constexpr char LIGHTSONACTIVATE_SETTING_NIGHT_THEME[] = "LightsOnActivate() - Setting NIGHT theme";
inline constexpr char LIGHTSOFFACTIVATE_SETTING_DAY_THEME[] = "LightsOffActivate() - Setting DAY theme";
inline constexpr char ACTIVE_TRIGGER_FOUND_AND_EXECUTED_SKIPPING_RESTORATION[] =
    "Active trigger found and executed - skipping restoration";
inline constexpr char NO_BLOCKING_INTERRUPTS_RESTORING_TO[] = "No blocking interrupts - restoring to '%s'";
inline constexpr char LOADED_SUCCESSFULLY[] = "%s loaded successfully";
inline constexpr char SETTHEME_CALLED[] = "SetTheme() called";
inline constexpr char STYLEMANAGER_THEME_APPLIED[] = "StyleManager: Theme applied: %s";
inline constexpr char TEST_ERROR_INJECTION_ARMED[] = "Test error injection armed";
inline constexpr char ERROR_REPORTED[] = "Error reported: %s";
inline constexpr char KEY_PRESENT_ACTIVATE_LOADING_KEY_PANEL[] = "KeyPresentActivate() - Loading KEY panel";
inline constexpr char KEY_NOT_PRESENT_ACTIVATE_LOADING_KEY_PANEL[] = "KeyNotPresentActivate() - Loading KEY panel";

} // namespace test_events

} // namespace clarity
