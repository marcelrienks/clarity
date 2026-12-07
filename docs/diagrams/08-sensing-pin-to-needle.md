# Sensing: pin to needle

Both sensors are sampled on every `Tick()` whichever panel is shown (Q-21), so a sensor warning can raise the error panel over Key, Lock or Config and the filters stay current.

```mermaid
flowchart TD
  A["BoardIo::AnalogReadMilliVolts(pin)"] --> B["AnalogChannel::Sample(now, mV)<br/>sum += mV, count++"]
  B --> C{"now - window_start at least sample_ms?<br/>250, 500, 1000 or 2000"}
  C -- "no" --> W["return, updated_ false"]
  C -- "yes" --> D["CloseWindow: mean mV, updated_ true"]
  D --> E{"mean inside PlausibleRange?"}
  E -- "no" --> F["plausible_ false, hold last good value"]
  F --> G{"fault_reported_ ?"}
  G -- "no" --> H["ErrorLog::Report Warning<br/>Fault SensorImplausible<br/>one per episode"]
  G -- "yes" --> HOLD["nothing"]
  E -- "yes" --> I["plausible_ true<br/>re-arms fault_reported_"]
  I --> J["Transfer::Apply(mV)<br/>LinearTransfer pressure or TableTransfer NTC"]
  J --> K["x = value * scale + offset<br/>calibration in bar or degrees C"]
  K --> L{"has_value_?"}
  L -- "no" --> M["seed: value = x"]
  L -- "yes" --> N["IIR: value += 0.25 * (x - value)"]
  M --> O["OilSensors::Readings()<br/>OilReadings has_pressure, pressure_bar, has_temperature, temperature_c"]
  N --> O
  O --> P["ScreenManager::Update hands to OemOilPanel by value"]
  P --> Q["PressureScaleValue: bar x 10 clamp 0 to 60<br/>TemperatureScaleValue: clamp 0 to 120"]
  Q --> R["Gauge::AnimateTo"]
```

Pressure uses a `LinearTransfer` built from the sender and the 10k/20k divider. Temperature uses a `TableTransfer` from `MakeNtcTable` over 20 datasheet points, insertion-sorted by millivolts. The unit settings are not used by the sensors (Q-03). A `[T]` reading line is printed only when the 0.1 bar or 1 degree value changes.

```mermaid
sequenceDiagram
  participant CFG as ConfigPanel Write
  participant SS as SettingsService
  participant APP as App::ApplySettingsOnChange
  participant OS as OilSensors::ApplySettings
  participant SM as ScreenManager::ApplySettings
  participant OIL as OemOilPanel
  participant SP as SplashPanel
  CFG->>SS: Update(copy with changed field)
  SS->>SS: settings_ = new, ++revision_, Save
  Note over APP: next Tick, after Apply
  APP->>SS: Revision() differs from applied_revision_
  APP->>APP: log Settings: applied
  APP->>APP: display_.SetBrightness, inputs_.SetButtonDebounce
  APP->>OS: ApplySettings(settings), skip if equal to applied_
  OS->>OS: SetUpdateRate and SetCalibration for each sensor
  APP->>SM: ApplySettings(settings)
  SM->>OIL: ApplySettings, dead-band applied in next Update
  SM->>SP: SetDurationMs(splash_ms)
  Note over APP: long press time is refreshed every pass instead
```

Settings reach consumers by polling a revision counter. Nothing calls back. Default panel and Show Splash are not in this path: they are read once at boot.
