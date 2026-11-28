#include "app/app.h"
#include "definitions/types.h"
#include "managers/error_manager.h"
#include "utilities/logging.h"
#include "utilities/test_inject.h"
#include <Arduino.h>
#include <algorithm>
#include <esp_system.h>
#include <string>

namespace clarity
{

namespace
{
/// Set when Begin() fails: Tick() then does nothing but wait for the restart
constexpr uint32_t FATAL_RESTART_DELAY_MS = 5000;

// Loop sleep bounds: at least 1 ms to yield to other tasks, at most 10 ms so inputs are sampled well inside
// the 30 ms debounce period
constexpr uint32_t LOOP_MIN_SLEEP_MS = 1;
constexpr uint32_t LOOP_MAX_SLEEP_MS = 10;
} // namespace

App::App() : inputs_(io_), screens_(io_, theme_, settings_)
{
}

bool App::Begin()
{
    log_i("Starting Clarity service initialization...");

#ifdef CLARITY_TEST_FAIL_INIT
    // Test only (D-04): force the failed-init path
    log_t("Test: forcing service initialization failure");
    return false;
#endif

    // lv_init(), the panel, the draw buffers and the LVGL display
    if (!display_.Begin())
    {
        log_e("DisplayDriver initialization failed");
        ErrorManager::Instance().ReportCriticalError("App", "DisplayDriver initialization failed");
        return false;
    }

    // ADC resolution and attenuation, once, before the sensors take their first reading
    io_.Begin();

    // Initialises NVS and loads the settings, migrating older NVS data
    settings_.Begin();
    applied_revision_ = settings_.Revision();

    log_t("System ready");

    // Starts on Day: the lights signal selects Night once it is sampled
    theme_.Init();

    test_inject::Begin(&io_);

    // Seed every input from its first read, then decide the first panel from the inputs: a key or lock
    // that is active at boot shows its panel directly and skips the default panel and its splash
    UpdateButtonThresholds();
    ApplySettings();
    inputs_.Begin(millis());
    screens_.Begin(inputs_.Vehicle());

    log_i("Clarity application started successfully");
    return true;
}

void App::EnterFatalState()
{
    log_e("Service initialization failed - restarting in %u ms", (unsigned)FATAL_RESTART_DELAY_MS);
    log_t("Service initialization failed - restarting");
    fatal_ = true;
    fatal_at_ms_ = millis();
}

void App::Tick()
{
    // Init failed: touch nothing and restart after a delay
    if (fatal_)
    {
        if (millis() - fatal_at_ms_ >= FATAL_RESTART_DELAY_MS)
        {
            esp_restart();
        }
        delay(10);
        return;
    }

    UpdateButtonThresholds();
    inputs_.Sample(millis());

    // The button first, then the debug error line, then the vehicle lines and errors. Everything is acted on in
    // the pass it arrives (Q-07): the panel only returns an intent, applied by Apply() below
    const core::ButtonEvent button = inputs_.Button();
    if (button == core::ButtonEvent::Long)
    {
        log_t("Long press triggered during hold");
    }
    screens_.OnButton(button);

    if (inputs_.DebugErrorEdge())
    {
        ReportDebugErrors();
    }
    test_inject::Poll();

    // The single transition point. Overrides, the error panel included, wait for the splash to finish (Q-06)
    screens_.Apply(inputs_.Vehicle(), ErrorManager::Instance().ShouldTriggerErrorPanel());
    ApplySettingsOnChange();

    // Every pass: a panel that animates skips its own updates until the animation ends
    screens_.Update(millis());

    // The only lv_timer_handler() call: it renders and runs LVGL timers, and returns the ms until the next is due
    const uint32_t idle_ms = lv_timer_handler();
    delay(std::clamp<uint32_t>(idle_ms, LOOP_MIN_SLEEP_MS, LOOP_MAX_SLEEP_MS));
}

/// Long press threshold from the settings; set every pass so a change applies to the press in progress
void App::UpdateButtonThresholds()
{
    inputs_.SetButtonThresholds(core::InputSampler::DEFAULT_MIN_SHORT_MS,
                                static_cast<uint32_t>(settings_.Get().longPressMs));
}

/// Hands the current settings to their consumers: backlight, button debounce and the oil panel (D-05)
void App::ApplySettings()
{
    const core::Settings &settings = settings_.Get();
    display_.SetBrightness(settings.brightnessPct);
    inputs_.SetButtonDebounce(settings.debounceMs);
    screens_.ApplySettings(settings);
}

/// The Config menu edits the settings as they are chosen: a revision change is what reaches the consumers
void App::ApplySettingsOnChange()
{
    if (settings_.Revision() != applied_revision_)
    {
        applied_revision_ = settings_.Revision();
        log_t("Settings changed - applying");
        ApplySettings();
    }
}

/// Debug builds only: the test button (GPIO 34) reports one warning, one error and one critical error
void App::ReportDebugErrors()
{
#ifdef CLARITY_DEBUG
    log_t("ErrorActivate() - Debug error button pressed, generating test errors");

    // Three test errors with unique timestamps, as the old debug trigger generated
    const std::string stamp = std::to_string(millis());
    ErrorManager &errors = ErrorManager::Instance();
    errors.ReportWarning("DebugTest", "Test warning from debug error trigger @" + stamp);
    errors.ReportError(ErrorLevel::ERROR, "DebugTest", "Test error from debug error trigger @" + stamp);
    errors.ReportCriticalError("DebugTest", "Test critical error from debug error trigger @" + stamp);

    log_t("Debug errors generated: 1 WARNING, 1 ERROR, 1 CRITICAL - error panel will load automatically");
#endif
}

} // namespace clarity
