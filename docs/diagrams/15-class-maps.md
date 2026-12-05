# Class maps

```mermaid
classDiagram
  direction LR
  class App {
    -ErrorLog errors_
    -BoardIo io_
    -DisplayDriver display_
    -SettingsService settings_
    -Inputs inputs_
    -OilSensors oil_sensors_
    -Theme theme_
    -ScreenManager screens_
    -uint32 applied_revision_
    -FaultCode fault_
    +Begin() bool
    +Tick()
    +EnterFatalState()
  }
  class ScreenManager {
    -Navigator navigator_
    -Panel* active_
    +Begin(vehicle)
    +OnButton(event)
    +Apply(vehicle, errors_active)
    +Update(now, readings)
    +ApplySettings(settings)
    -Execute(NavStep)
    -Handle(NavEvent)
    -Load(panel, key)
  }
  class Navigator {
    -PanelId current_
    -PanelId user_panel_
    -PanelId splash_target_
    -NavIntent intent_
    -VehicleInputs vehicle_
    -DisplayRequest applied_
    +Begin(vehicle, user_panel, show_splash) NavStep
    +OnIntent(intent)
    +Step(vehicle, errors_active, splash_finished) NavStep
  }
  class Panel {
    <<abstract>>
    #lv_obj_t* screen_
    +Enter(theme)
    +Exit()
    +Update(now)
    +OnButton(event) NavIntent
    +Finished() bool
    #Build(screen, theme)*
    #OnExit()
  }
  class SplashPanel
  class OemOilPanel
  class KeyPanel
  class LockPanel
  class ErrorPanel
  class ConfigPanel
  App *-- ScreenManager
  ScreenManager *-- Navigator
  ScreenManager *-- SplashPanel
  ScreenManager *-- OemOilPanel
  ScreenManager *-- KeyPanel
  ScreenManager *-- LockPanel
  ScreenManager *-- ErrorPanel
  ScreenManager *-- ConfigPanel
  Panel <|-- SplashPanel
  Panel <|-- OemOilPanel
  Panel <|-- KeyPanel
  Panel <|-- LockPanel
  Panel <|-- ErrorPanel
  Panel <|-- ConfigPanel
  ScreenManager o-- Panel : active_
```

Top of the shell: `App` composes, `ScreenManager` performs, `Navigator` decides, six `Panel` subclasses draw.

```mermaid
classDiagram
  direction LR
  class Panel
  class OemOilPanel {
    -Settings settings_
    -OilReadings readings_
    -Gauge pressure_gauge_
    -Gauge temperature_gauge_
    +SetReadings(r)
    +ApplySettings(s)
  }
  class KeyPanel {
    -IconView icon_
    -KeyState state_
    +SetState(state)
  }
  class LockPanel {
    -IconView icon_
  }
  class ErrorPanel {
    -ErrorLog& log_
    -ErrorView view_
  }
  class ConfigPanel {
    -SettingsService& settings_
    -MenuWheel wheel_
    -ConfigMenu menu_
    -Write(field, option)
  }
  class SplashPanel {
    -Phase phase_
    -int fade_ms_
    +SetDurationMs(ms)
  }
  class Gauge {
    -GaugeSpec spec_
    -GaugeMotion motion_
    -lv_obj_t* scale_
    -lv_obj_t* needle_[3]
    +Build(parent, theme)
    +AnimateTo(value)
    +SetValue(value)
    +Restyle(palette)
    +Animating() bool
  }
  class GaugeMotion {
    <<core>>
    +Next(value) Step
    +Settled(at)
    +Jump(to)
    +Reset()
  }
  class IconView
  class MenuWheel {
    -array rows_[5]
    -vector items_
    -size_t index_
  }
  class ErrorView {
    -uint32 revision_
    -size_t index_
    +Show(log, index) bool
  }
  class ConfigMenu {
    <<core>>
    -MenuNavigator nav_
    -vector MenuRow rows_
    +Reset(s)
    +Refresh(s)
    +Next() bool
    +Activate(s) MenuAction
  }
  class Theme {
    +Apply(id) bool
    +Colors() Palette
  }
  Panel <|-- OemOilPanel
  Panel <|-- KeyPanel
  Panel <|-- LockPanel
  Panel <|-- ErrorPanel
  Panel <|-- ConfigPanel
  Panel <|-- SplashPanel
  OemOilPanel *-- Gauge
  Gauge *-- GaugeMotion
  KeyPanel *-- IconView
  LockPanel *-- IconView
  ErrorPanel *-- ErrorView
  ConfigPanel *-- MenuWheel
  ConfigPanel *-- ConfigMenu
  Gauge ..> Theme
  MenuWheel ..> Theme
  ErrorView ..> Theme
```

Widgets hold non-owning `lv_obj_t` pointers valid from `Build()` until `Exit()`. A `Gauge` must not move or be copied after `Build()`: the scale keeps a pointer to it.

```mermaid
classDiagram
  direction LR
  class InputSampler {
    -DebouncedInput key_present_
    -DebouncedInput key_not_present_
    -DebouncedInput lock_
    -DebouncedInput lights_
    -DebouncedInput button_
    -ButtonFsm button_fsm_
    +Begin(now, raw)
    +Sample(now, raw)
    +Vehicle() VehicleInputs
    +Button() ButtonEvent
    +DebugErrorEdge() bool
  }
  class DebouncedInput
  class ButtonFsm
  class AnalogChannel {
    -Transfer transfer_
    -Calibration calibration_
    -PlausibleRange limits_
    -float alpha_
    +Sample(now, mV)
    +Value() float
    +Plausible() bool
    +HasValue() bool
  }
  class Transfer
  class LinearTransfer
  class TableTransfer
  class ErrorLog {
    -array ring_[10]
    -uint32 revision_
    +Report(...) bool
    +Expire(now)
    +DismissAt(i)
    +Clear()
  }
  class BootGuard {
    +OnBoot(reset) bool
    +OnInitFailure() bool
    +OnTick(uptime) bool
  }
  class KeyValueStore {
    <<interface>>
  }
  class SettingsStore {
    +Load(report) Settings
    +Save(settings) bool
  }
  class NvsStore
  class InMemoryKeyValueStore
  class Settings
  InputSampler *-- DebouncedInput
  InputSampler *-- ButtonFsm
  AnalogChannel *-- Transfer
  Transfer o-- LinearTransfer
  Transfer o-- TableTransfer
  KeyValueStore <|.. NvsStore
  KeyValueStore <|.. InMemoryKeyValueStore
  SettingsStore --> KeyValueStore
  SettingsStore ..> Settings
```

Everything in `clarity::core` except `NvsStore` (which is `clarity::hal`). No allocation in this set except `ConfigMenu` (shown in the previous map) and the test-only `InMemoryKeyValueStore`.

```mermaid
classDiagram
  direction LR
  class Inputs {
    -BoardIo& gpio_
    -InputSampler sampler_
    +Begin(now)
    +Sample(now)
    +Vehicle()
    +Button()
    +DebugErrorEdge()
  }
  class OilSensors {
    -OilPressureSensor pressure_
    -OilTemperatureSensor temperature_
    -Settings applied_
    +Update(now)
    +ApplySettings(s)
    +Readings() OilReadings
  }
  class OilPressureSensor {
    -BoardIo& board_io_
    -ErrorLog& errors_
    -AnalogChannel channel_
    -bool fault_reported_
  }
  class OilTemperatureSensor {
    -BoardIo& board_io_
    -ErrorLog& errors_
    -AnalogChannel channel_
    -bool fault_reported_
  }
  class SettingsService {
    -NvsStore store_
    -SettingsStore settings_store_
    -Settings settings_
    -uint32 revision_
    +Begin()
    +Update(s) bool
    +Get() Settings
    +Revision() uint32
  }
  class BoardIo {
    +Begin()
    +PinMode(pin, mode)
    +DigitalRead(pin) bool
    +AnalogReadMilliVolts(pin) uint16
  }
  class DisplayDriver {
    -Panel_GC9A01 panel_instance_
    -Light_PWM light_instance_
    -Bus_SPI bus_instance_
    -uint8* buffers_[2]
    +Begin() bool
    +SetBrightness(percent)
    +IsReady() bool
  }
  Inputs --> BoardIo
  OilPressureSensor --> BoardIo
  OilTemperatureSensor --> BoardIo
  OilSensors *-- OilPressureSensor
  OilSensors *-- OilTemperatureSensor
```

The app layer sits between hardware and core: it reads pins through `BoardIo`, feeds core logic, and hands plain values (`VehicleInputs`, `OilReadings`, `Settings`) onward.
