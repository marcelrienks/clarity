#pragma once

#include <cstdint>

#include "app/inputs.h"
#include "app/settings_service.h"
#include "clarity/core/error_log.h"
#include "hal/board_io.h"
#include "hal/display_driver.h"
#include "ui/screen_manager.h"
#include "ui/theme.h"

namespace clarity
{

/**
 * @class App
 * @brief Composition root (A-01): owns every long-lived object by value, in construction order
 *
 * @details Order: ErrorLog, BoardIo, DisplayDriver, SettingsService (NVS and the typed settings), Inputs, Theme,
 * ScreenManager. Each takes references to what it needs; there are no globals and no factories. The
 * constructors only wire references: nothing touches hardware, NVS or LVGL until Begin(), which is why an
 * `std::optional<App>` can be constructed in `setup()` and why the order of Begin() matters (LVGL first).
 *
 * @concurrency (C-09) All firmware state is owned by the Arduino loop task: `setup()`, `Tick()` and every
 * object here run on it, and LVGL is never touched from another task. ISRs and other tasks (Wi-Fi, BLE, if
 * ever added) may only post to a queue that Tick() drains. There is no mutex anywhere in the core.
 */
class App
{
  public:
    App();
    App(const App &) = delete;
    App &operator=(const App &) = delete;

    /// Initialises hardware, settings and the first panel. Returns false when a required step failed; the
    /// caller then calls EnterFatalState()
    bool Begin();

    /// One loop pass: sample inputs, act on the button, resolve the display, update the panel and pump LVGL
    /// once. Sleeps until LVGL's next timer is due, at most LOOP_MAX_SLEEP_MS
    void Tick();

    /// Fatal state (H-01): shows the fault screen when the display works, then Tick() only waits and restarts the
    /// device after 10 s. After 3 consecutive failed starts (counter in RTC memory) it stays on the screen instead
    void EnterFatalState();

  private:
    /// Shown as F<code> on the fault screen
    enum class FaultCode : uint8_t
    {
        None = 0,
        DisplayInit = 1,
        TestForced = 2,
    };

    void ShowFaultScreen();
    void UpdateButtonThresholds();
    void ApplySettings();
    void ApplySettingsOnChange();
    void ReportDebugErrors();

    // Construction order is the order of the members below
    core::ErrorLog errors_;
    hal::BoardIo io_;
    DisplayDriver display_;
    SettingsService settings_;
    Inputs inputs_;
    Theme theme_;
    ScreenManager screens_;

    uint32_t applied_revision_ = 0;
    FaultCode fault_ = FaultCode::None;
    bool fatal_ = false;
    bool restart_ = false;
    uint32_t fatal_at_ms_ = 0;
#ifdef CLARITY_DEBUG
    uint32_t last_heap_log_ms_ = 0; ///< T-05: when the heap budget was last logged
#endif
};

} // namespace clarity
