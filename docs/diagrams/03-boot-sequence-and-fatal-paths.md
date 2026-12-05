# Boot sequence and fatal paths

`App::Begin()` does the work, LVGL first. Each failure sets a `FaultCode` and `main.cpp` calls `EnterFatalState()`.

```mermaid
flowchart TD
  S["setup(): log version, app.emplace()"] --> B1
  B1["1. esp_reset_reason()<br/>ClassifyReset: PowerOn, Unexpected, Other<br/>boot_guard.OnBoot() returns crash_loop<br/>enableLoopWDT() 5 s"] --> B2
  B2{"CLARITY_TEST_FAIL_INIT?"}
  B2 -- "yes" --> F02["fault F02 TestForced<br/>log: Test: forced init failure"]
  B2 -- "no" --> B3
  B3["2. DisplayDriver::Begin()<br/>init, initDMA, 2 DMA buffers,<br/>lv_init, tick from millis, LVGL display"] --> B3ok{"ok?"}
  B3ok -- "no" --> F01["fault F01 DisplayInit<br/>ReportError Critical"]
  B3ok -- "yes" --> B4
  B4{"3. crash_loop?<br/>failed_starts at least 3"}
  B4 -- "yes" --> F03["fault F03 CrashLoop<br/>display is up, so screen shows"]
  B4 -- "no" --> B5
  B5["4. BoardIo::Begin()<br/>ADC 12 bit, 11 dB"] --> B6
  B6["5. SettingsService::Begin()<br/>NvsStore::Begin, migrate, load<br/>revision_ = 1"] --> B7
  B7["6. log: System ready<br/>warn UnexpectedReset if panic or WDT"] --> B8
  B8["7. Theme::Init Day<br/>test_inject::Begin<br/>UpdateButtonThresholds<br/>ApplySettings to consumers<br/>Inputs::Begin seeds from first read"] --> B9
  B9["8. ScreenManager::Begin(vehicle)<br/>first panel from the inputs"] --> OK["return true: loop runs Tick()"]
  F01 --> FS
  F02 --> FS
  F03 --> FS
  FS["EnterFatalState()"]
  FS --> FS1{"fault is CrashLoop?"}
  FS1 -- "yes" --> STAY["stay: log Fatal: staying on the fault screen"]
  FS1 -- "no" --> FS2{"boot_guard.OnInitFailure()<br/>failed_starts under 3?"}
  FS2 -- "yes" --> RESTART["log Fatal: restarting<br/>ShowFaultScreen, esp_restart() after 10 s"]
  FS2 -- "no" --> STAY
  STAY --> SCR["ShowFaultScreen if display ready:<br/>System fault / F code<br/>one lv_refr_now"]
  RESTART --> SCR
```

**In practice only F03 shows the screen:** F01 means the display never came up and F02 is raised before it starts. `Tick()` in the fatal state only waits, then restarts after 10 s when `restart_` is set. The default panel and Show Splash are read once in step 8, so a Config change applies from the next boot.

```mermaid
stateDiagram-v2
  [*] --> Counting: OnBoot called, stable = 0
  Counting --> Reset: PowerOn reset or magic invalid
  Reset --> Counting: magic set, counters 0, stable = 1
  Counting --> FailedStart: Unexpected reset and previous run never stable
  FailedStart --> Counting: failed_starts + 1
  Counting --> InitFail: App init fails, OnInitFailure
  InitFail --> Counting: failed_starts + 1 up to 3
  Counting --> Stable: OnTick uptime 30 s
  Stable --> [*]: failed_starts = 0, stable = 1
  Counting --> Limit: failed_starts reaches 3
  Limit --> [*]: stay on fault screen until power cycle
```

**BootGuard (Q-19)** is plain data in `RTC_NOINIT_ATTR` memory: survives panic, watchdog and software reset, not a power cycle. `magic = 0xC1A71F01` tells valid state from power-up noise. A crash after a long good run does not count because `stable` is already 1.
