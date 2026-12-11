# One loop pass: `App::Tick()`

The order matters. The debug error line, injected errors and the oil sensors run before `Apply()` so an error or sensor warning is seen in the pass that raises it.

```mermaid
sequenceDiagram
  autonumber
  participant L as loop / App::Tick
  participant BG as BootGuard
  participant I as Inputs + InputSampler
  participant SM as ScreenManager
  participant P as active Panel
  participant NAV as core::Navigator
  participant E as ErrorLog
  participant O as OilSensors
  participant LV as LVGL
  L->>L: fatal_? then wait, maybe esp_restart and return
  L->>BG: OnTick(millis) clears failed_starts at 30 s
  L->>I: SetButtonThresholds(50, long_press_ms from settings)
  L->>I: Sample(now): read pins, debounce, ButtonFsm
  I-->>L: Button() Short, Long or None
  L->>L: log Button: short or long (acted on in Apply)
  opt debug error edge
    L->>E: ReportDebugErrors: warning, error, critical
  end
  L->>E: test_inject::Poll may ReportError
  L->>E: Expire(now) drops shown warnings (3 s) and errors (5 s)
  L->>O: Update(now): sample both sensors
  L->>SM: Apply(now, vehicle, button, inputs)
  SM->>NAV: Step(in, errors, press)
  NAV-->>SM: NavStep: events in order, at most one load, press handling
  SM->>I: CancelPress() when the step cancels the press, log Button: cancelled
  SM->>P: active screen only: OnActiveButton(press), Deactivate goes back to the navigator
  SM->>SM: Handle events: log_t lines, Theme::Apply
  SM->>SM: Load(panel): Enter next, then Exit previous
  SM->>E: MarkShown(serial) for the error on screen
  L->>L: ApplySettingsOnChange: revision changed? ApplySettings
  L->>SM: Update(now, oil_sensors_.Readings())
  SM->>P: SetReadings (oil) then active Update(now)
  L->>LV: lv_timer_handler() the only call, returns idle ms
  L->>L: delay(clamp(idle_ms, 1, 10))
```

No heap churn in steady state: the per-pass path uses fixed-size state (`NavStep` holds 32 events inline). Allocation happens only on events: LVGL objects on `Enter()`, animation starts, label text, and one `ConfigMenu` rebuild per Config button press. Worst-case `Tick()` must stay well under the 5 s loop watchdog; debug builds log it past 20 ms.
