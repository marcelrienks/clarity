#include "app/app.h"
#include "clarity/core/boot_guard.h"
#include "utilities/error_report.h"
#include "utilities/logging.h"
#include "utilities/test_inject.h"
#include <Arduino.h>
#include <algorithm>
#include <esp_attr.h>
#include <esp_system.h>
#include <string>

namespace clarity
{

namespace
{
/// Fatal state: the fault screen stays up this long before the restart
constexpr uint32_t FATAL_RESTART_DELAY_MS = 10000;

/// Survives a software restart, panic and watchdog reset but not a power cycle. Counts consecutive failed starts:
/// a failed init, or a panic or watchdog reset before 30 s of uptime (Q-19). At 3 the device stays on the fault screen
RTC_NOINIT_ATTR core::BootGuard boot_guard;

core::ResetClass ClassifyReset(esp_reset_reason_t reason)
{
    switch (reason)
    {
        case ESP_RST_POWERON:
            return core::ResetClass::PowerOn;
        case ESP_RST_PANIC:
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
            return core::ResetClass::Unexpected; // a reset the firmware did not ask for
        default:
            return core::ResetClass::Other;
    }
}

[[maybe_unused]] const char *ResetReasonName(esp_reset_reason_t reason)
{
    switch (reason)
    {
        case ESP_RST_POWERON:
            return "power-on";
        case ESP_RST_SW:
            return "software restart";
        case ESP_RST_PANIC:
            return "panic";
        case ESP_RST_INT_WDT:
            return "interrupt watchdog";
        case ESP_RST_TASK_WDT:
            return "task watchdog";
        case ESP_RST_WDT:
            return "other watchdog";
        case ESP_RST_DEEPSLEEP:
            return "deep sleep";
        case ESP_RST_BROWNOUT:
            return "brownout";
        case ESP_RST_EXT:
            return "external pin";
        default:
            return "unknown";
    }
}

// Loop sleep bounds: at least 1 ms to yield to other tasks, at most 10 ms so inputs are sampled well inside
// the 30 ms debounce period
constexpr uint32_t LOOP_MIN_SLEEP_MS = 1;
constexpr uint32_t LOOP_MAX_SLEEP_MS = 10;

#ifdef CLARITY_DEBUG
/// The heap budget is logged at boot and at this interval in debug builds
constexpr uint32_t HEAP_LOG_INTERVAL_MS = 60000;

/// Free heap, lowest free heap since boot and the largest allocatable block. LVGL allocates from the heap
/// (see lv_conf.h), so these cover its use too
void LogHeapBudget([[maybe_unused]] const char *when)
{
    log_i("Heap (%s): free %u B, min free %u B, largest block %u B", when, (unsigned)ESP.getFreeHeap(),
          (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
}
#endif
} // namespace

App::App() : settings_(errors_), inputs_(io_), oil_sensors_(io_, errors_), screens_(errors_, theme_, settings_)
{
}

bool App::Begin()
{
    [[maybe_unused]] const esp_reset_reason_t reason = esp_reset_reason();
    log_i("Reset reason: %s (%d)", ResetReasonName(reason), static_cast<int>(reason));
    const core::ResetClass reset_class = ClassifyReset(reason);
    const bool crash_loop = boot_guard.OnBoot(reset_class);
    const bool unexpected_reset = reset_class == core::ResetClass::Unexpected;
    if (unexpected_reset)
    {
        log_w("Unexpected reset: %s, %u since power-on, %u failed starts in a row", ResetReasonName(reason),
              (unsigned)boot_guard.unexpected, (unsigned)boot_guard.failed_starts);
    }

    // The loop task is subscribed to the task watchdog; the Arduino core resets it after every loop() pass,
    // so a Tick() that hangs ends in a task watchdog reset (5 s default timeout) instead of a frozen display
    enableLoopWDT();

    log_i("Starting Clarity service initialization...");

#ifdef CLARITY_TEST_FAIL_INIT
    // Test only: force the failed-init path
    log_t(test_events::TEST_FORCED_INIT_FAILURE);
    fault_ = FaultCode::TestForced;
    return false;
#endif

    // lv_init(), the panel, the draw buffers and the LVGL display
    if (!display_.Begin())
    {
        log_e("DisplayDriver initialization failed");
        ReportError(errors_, core::ErrorLevel::Critical, "App", "DisplayDriver initialization failed");
        fault_ = FaultCode::DisplayInit;
        return false;
    }

    // Q-19: repeated panics or watchdog resets before the device has run for a while stop here, on the fault screen
    if (crash_loop)
    {
        log_e("Crash loop: %u failed starts in a row", (unsigned)boot_guard.failed_starts);
        fault_ = FaultCode::CrashLoop;
        return false;
    }

    // ADC resolution and attenuation, once, before the sensors take their first reading
    io_.Begin();

    // Initialises NVS and loads the settings, migrating older NVS data
    settings_.Begin();
    applied_revision_ = settings_.Revision();

    log_t(test_events::SYSTEM_READY);
#ifdef CLARITY_DEBUG
    LogHeapBudget("boot");
    last_heap_log_ms_ = millis();
#endif

    // Visible on the device as a warning (the error panel shows it) after a panic or watchdog reset
    if (unexpected_reset)
    {
        errors_.Report(millis(), core::ErrorLevel::Warning, core::Fault::UnexpectedReset, "Reset",
                       "%s (%u since power-on)", ResetReasonName(reason), (unsigned)boot_guard.unexpected);
    }

    // Starts on Day: the lights signal selects Night once it is sampled
    theme_.Init();

    test_inject::Begin(&io_, &errors_);

    // Seed every input from its first read, then decide the first panel from the inputs: a key or lock
    // that is active at boot shows its panel directly and skips the default panel and its splash
    UpdateButtonThresholds();
    ApplySettings();
    inputs_.Begin(millis());
    screens_.Begin(inputs_.Vehicle());

    // The failed-start count ends in Tick(), once the device has run for BootGuard::STABLE_UPTIME_MS (Q-19)
    log_i("Clarity application started successfully");
    return true;
}

void App::EnterFatalState()
{
    // A crash loop is already at the limit: it stays on the fault screen without counting the start again
    const bool restart = fault_ != FaultCode::CrashLoop && boot_guard.OnInitFailure();
    log_e("Fatal fault F%02u (failed start %u of %u)", static_cast<unsigned>(fault_),
          (unsigned)boot_guard.failed_starts, (unsigned)core::BootGuard::MAX_FAILED_STARTS);
    // NOLINTNEXTLINE(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
    if (restart)
    {
        log_t(test_events::FATAL_RESTARTING);
    }
    else
    {
        log_t(test_events::FATAL_STAYING);
    }
    ShowFaultScreen();
    fatal_ = true;
    restart_ = restart;
    fatal_at_ms_ = millis();
}

/// Minimal fault screen: only when the display came up, and nothing but LVGL's own objects are needed
void App::ShowFaultScreen()
{
    if (!display_.IsReady())
    {
        return;
    }
    lv_obj_t *screen = display_.GetScreen();
    lv_obj_clean(screen);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text_fmt(label, "System fault\nF%02u", static_cast<unsigned>(fault_));
    lv_obj_set_style_text_color(label, lv_color_hex(0xFF3030), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(label);
    lv_refr_now(nullptr); // renders once; the one lv_timer_handler() call stays in Tick()
}

void App::Tick()
{
#ifdef CLARITY_DEBUG
    const uint32_t tick_start_us = micros();
#endif
    // Init failed: touch nothing and restart after a delay
    if (fatal_)
    {
        if (restart_ && millis() - fatal_at_ms_ >= FATAL_RESTART_DELAY_MS)
        {
            esp_restart();
        }
        delay(10);
        return;
    }

    if (boot_guard.OnTick(millis()))
    {
        log_i("Stable for %u s: failed-start count cleared", (unsigned)(core::BootGuard::STABLE_UPTIME_MS / 1000));
    }

    UpdateButtonThresholds();
    inputs_.Sample(millis());

    // The button first, then the debug error line, then the vehicle lines and errors. Everything is acted on in
    // the pass it arrives (Q-07): the panel only returns an intent, applied by Apply() below
    const core::ButtonEvent button = inputs_.Button();
    // NOLINTBEGIN(bugprone-branch-clone): the log_t bodies differ in test builds, empty in release
    if (button == core::ButtonEvent::Short)
    {
        log_t(test_events::BUTTON_SHORT);
    }
    else if (button == core::ButtonEvent::Long)
    {
        log_t(test_events::BUTTON_LONG);
    }
    // NOLINTEND(bugprone-branch-clone)
    screens_.OnButton(button);

    if (inputs_.DebugErrorEdge())
    {
        ReportDebugErrors();
    }
    test_inject::Poll();

    // The single transition point. Overrides, the error panel included, wait for the splash to finish (Q-06)
    // Sensors are sampled whatever panel is shown (Q-21), before Apply(), so a sensor warning is seen in this pass
    errors_.Expire(millis());
    oil_sensors_.Update(millis());
    screens_.Apply(inputs_.Vehicle(), errors_.HasActive());
    ApplySettingsOnChange();

    // Every pass: a panel that animates skips its own updates until the animation ends
    screens_.Update(millis(), oil_sensors_.Readings());

    // The only lv_timer_handler() call: it renders and runs LVGL timers, and returns the ms until the next is due
    const uint32_t idle_ms = lv_timer_handler();

#ifdef CLARITY_DEBUG
    // Worst-case Tick() (work only, not the sleep below) must stay well under the 5 s watchdog timeout
    const uint32_t tick_us = micros() - tick_start_us;
    if (tick_us > worst_tick_us_)
    {
        worst_tick_us_ = tick_us;
        if (worst_tick_us_ >= 20000)
        {
            log_i("Worst-case Tick: %u us", (unsigned)worst_tick_us_);
        }
    }
#endif
#ifdef CLARITY_DEBUG
    if (millis() - last_heap_log_ms_ >= HEAP_LOG_INTERVAL_MS)
    {
        last_heap_log_ms_ = millis();
        LogHeapBudget("60 s");
    }
#endif
    delay(std::clamp<uint32_t>(idle_ms, LOOP_MIN_SLEEP_MS, LOOP_MAX_SLEEP_MS));
}

/// Long press threshold from the settings; set every pass so a change applies to the press in progress
void App::UpdateButtonThresholds()
{
    inputs_.SetButtonThresholds(core::InputSampler::DEFAULT_MIN_SHORT_MS,
                                static_cast<uint32_t>(settings_.Get().long_press_ms));
}

/// Hands the current settings to their consumers: backlight, button debounce, the oil sensors and the oil panel
void App::ApplySettings()
{
    const core::Settings &settings = settings_.Get();
    display_.SetBrightness(settings.brightness_pct);
    inputs_.SetButtonDebounce(settings.debounce_ms);
    oil_sensors_.ApplySettings(settings);
    screens_.ApplySettings(settings);
}

/// The Config menu edits the settings as they are chosen: a revision change is what reaches the consumers
void App::ApplySettingsOnChange()
{
    if (settings_.Revision() != applied_revision_)
    {
        applied_revision_ = settings_.Revision();
        log_t(test_events::SETTINGS_APPLIED);
        ApplySettings();
    }
}

/// Debug builds only: the test button (GPIO 34) reports one warning, one error and one critical error
void App::ReportDebugErrors()
{
#ifdef CLARITY_DEBUG
    // Three test errors with unique timestamps, as the old debug trigger generated
    const std::string stamp = std::to_string(millis());
    ReportError(errors_, core::ErrorLevel::Warning, "DebugTest",
                ("Test warning from debug error trigger @" + stamp).c_str());
    ReportError(errors_, core::ErrorLevel::Error, "DebugTest",
                ("Test error from debug error trigger @" + stamp).c_str());
    ReportError(errors_, core::ErrorLevel::Critical, "DebugTest",
                ("Test critical error from debug error trigger @" + stamp).c_str());

    log_t(test_events::TEST_DEBUG_ERRORS_REPORTED);
#endif
}

} // namespace clarity
