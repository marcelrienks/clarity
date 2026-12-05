# Architecture

Functional core, imperative shell. Decisions live in `lib/core` as pure functions and small state machines over plain values and a time argument. Only the shell touches GPIO, ADC, NVS and LVGL. One thread: `setup()`, `Tick()` and LVGL all run on the Arduino loop task.

```mermaid
flowchart TB
  subgraph APP["app: composition root (src/app, src/main.cpp)"]
    direction LR
    main["main.cpp<br/>std::optional of App"]
    App["App"]
    Inputs["Inputs"]
    OilSensors["OilSensors<br/>OilPressureSensor<br/>OilTemperatureSensor"]
    SettingsService["SettingsService"]
  end
  subgraph UI["ui: LVGL (src/ui, src/panels)"]
    direction LR
    ScreenManager["ScreenManager"]
    Panels["Splash, OemOil, Key,<br/>Lock, Error, Config panels"]
    Widgets["Gauge, IconView,<br/>MenuWheel, ErrorView"]
    Theme["Theme<br/>3 palettes + shared styles"]
  end
  subgraph HAL["hal: hardware (src/hal)"]
    direction LR
    BoardIo["BoardIo<br/>GPIO + ADC"]
    NvsStore["NvsStore<br/>Preferences / NVS"]
    DisplayDriver["DisplayDriver<br/>LovyanGFX + LVGL display + backlight"]
  end
  subgraph CORE["core: pure C++, host-tested (lib/core, clarity::core)"]
    direction LR
    Input["InputSampler<br/>DebouncedInput<br/>ButtonFsm"]
    Nav["Navigator<br/>ResolveDisplay<br/>EffectiveTheme"]
    Analog["AnalogChannel<br/>Transfer, front_end limits"]
    Motion["GaugeMotion"]
    Cfg["Settings, SettingsStore<br/>SETTINGS_MENU, ConfigMenu<br/>MenuNavigator"]
    Err["ErrorLog"]
    Boot["BootGuard"]
    KV["KeyValueStore (interface)"]
  end
  main --> App
  App --> Inputs
  App --> OilSensors
  App --> SettingsService
  App --> ScreenManager
  App --> DisplayDriver
  App --> BoardIo
  Inputs --> BoardIo
  OilSensors --> BoardIo
  SettingsService --> NvsStore
  ScreenManager --> Panels
  ScreenManager --> Theme
  Panels --> Widgets
  Widgets --> Theme
  Inputs --> Input
  OilSensors --> Analog
  ScreenManager --> Nav
  Widgets --> Motion
  Panels --> Cfg
  SettingsService --> Cfg
  App --> Boot
  App --> Err
  NvsStore -. "implements" .-> KV
  Cfg --> KV
  ScreenManager -. "SettingsService&" .-> SettingsService
```

**Four layers.** Arrows are "depends on / calls". `tools/check_layering.sh` fails CI if core includes a platform header, if ui or panels include `hal/` or `Arduino.h`, or if hal includes ui or panels. `ui` reaches `NvsStore` only through `app/settings_service.h`, which the check (direct includes only) does not trip.

```mermaid
flowchart LR
  subgraph ownership["Ownership: App owns by value, in this construction order"]
    direction TB
    A1["1. ErrorLog errors_"]
    A2["2. BoardIo io_"]
    A3["3. DisplayDriver display_"]
    A4["4. SettingsService settings_(errors_)"]
    A5["5. Inputs inputs_(io_)"]
    A6["6. OilSensors oil_sensors_(io_, errors_)"]
    A7["7. Theme theme_"]
    A8["8. ScreenManager screens_(errors_, theme_, settings_)"]
    A1 --> A2 --> A3 --> A4 --> A5 --> A6 --> A7 --> A8
  end
  subgraph sm["ScreenManager owns"]
    direction TB
    N["core::Navigator navigator_"]
    P1["SplashPanel"]
    P2["KeyPanel"]
    P3["LockPanel"]
    P4["OemOilPanel<br/>pressure_gauge_ + temperature_gauge_"]
    P5["ConfigPanel(settings)<br/>MenuWheel + core::ConfigMenu"]
    P6["ErrorPanel(errors)<br/>ErrorView"]
    AP["Panel* active_"]
  end
  subgraph ss["SettingsService owns"]
    direction TB
    NV["hal::NvsStore store_"]
    ST["core::SettingsStore(store_)"]
    SE["core::Settings settings_<br/>uint32 revision_"]
  end
  A8 --> sm
  A4 --> ss
```

Constructors only wire references. Nothing touches hardware, NVS or LVGL until `Begin()`, which is why `std::optional` can be built in `setup()`. Each panel owns its LVGL screen; `ScreenManager` owns the panels. File-scope globals are only: the optional `App`, `boot_guard` in RTC memory, `log_t_impl` repeat state, and `test_inject` pointers (test builds).
