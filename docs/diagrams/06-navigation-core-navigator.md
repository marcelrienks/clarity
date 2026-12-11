# Navigation: `core::Navigator`

All panel transition decisions. No LVGL, no logging, no clock. It returns a `NavStep`; `ScreenManager` performs it. Two things can be shown: a notification (the top active, undismissed one of error, key, lock) or the current screen (Q-46). At most one panel loads per pass.

```mermaid
flowchart TD
  START["Step(in, errors, press)"] --> UPD["Notifications::Update(conditions)"]
  UPD --> SP{"splash shown?"}
  SP -- "yes" --> SP1{"splash_finished?"}
  SP1 -- "yes" --> SP2["cancel_press, load the first screen"]
  SP1 -- "no" --> SP3{"press is short?"}
  SP3 -- "yes" --> SP4["skip_splash, load the first screen"]
  SP3 -- "no (long ignored)" --> OUT
  SP2 --> OUT
  SP4 --> OUT
  SP -- "no" --> TOP["now = Notifications::Top(errors)"]
  TOP --> CMP{"now differs from shown?<br/>(source, error serial, key state)"}
  CMP -- "yes" --> CAN["cancel_press: this pass's press is dropped"]
  CMP -- "no" --> PR{"press?"}
  PR -- "none" --> FIN
  PR -- "yes" --> WH{"what is shown"}
  WH -- "screen, view" --> SV["short: Next screen (if Count > 1)<br/>long: HasActions? mode Active : no actions"]
  WH -- "screen, active" --> SA["route_to_panel: the panel answers Stay or Deactivate"]
  WH -- "notification" --> NN["short: dismiss the one shown<br/>long: dismiss all"]
  SV --> FIN
  SA --> FIN
  NN --> FIN
  CAN --> FIN
  FIN["final = Notifications::Top(errors)<br/>events: lights, ApplyTheme(ThemeFor), lines cleared"] --> PRES["Present(final): events and one load"]
  PRES --> OUT["return NavStep"]
```

Rule order: splash, notification decision without the press, press routing, theme and lines, one load. A press acts only on what was shown when it went down: a change the press did not cause cancels it, also when the press completes in that pass (Q-52, Q-58). A dismiss is caused by the press, so what shows next does not cancel anything.

```mermaid
flowchart TD
  P["Present(final)"] --> E{"final equals shown?"}
  E -- "yes" --> N0["nothing"]
  E -- "no" --> NONE{"final is None?"}
  NONE -- "yes" --> R1["event RestoringToUserPanel<br/>Load(current screen), view mode"]
  NONE -- "no" --> A{"screen active?"}
  A -- "yes" --> D["mode = View, event Deactivated"]
  A -- "no" --> K
  D --> K{"error to error?"}
  K -- "yes" --> N1["no load: the panel redraws from the log"]
  K -- "no" --> AC["Activate event (Override: ..., error)<br/>Request(panel)<br/>ActiveTriggerFound if a lower priority one was behind<br/>Load(panel, key)"]
```

Notification panels: error, then key, then lock. Oil alarms are in `Notifications` but their panel arrives later.

```mermaid
flowchart LR
  subgraph NS["NavStep returned by Begin, Step and Deactivate"]
    direction TB
    ev["events[32] + count<br/>NavEventKind: Request, LightsOn, LightsOff, ApplyTheme,<br/>Key and Lock Activate and Deactivate, ErrorOccurred,<br/>ActiveTriggerFound, RestoringToUserPanel,<br/>ScreenNext, ScreenActive, ScreenView, ScreenNoActions, Deactivated,<br/>OverrideDismissed, ErrorDismissed, ErrorPanelLongPress, DismissedAll"]
    ld["load + panel + key + mode"]
    pr["cancel_press, route_to_panel + press, skip_splash, flash_no_actions"]
  end
  NS --> EX["ScreenManager::Execute"]
  EX --> H1["Handle each event in order"]
  H1 --> H2["log_t lines, SetMode, OnDeactivated, Theme::Apply"]
  EX --> H3["if load: Load(panel, key, mode)"]
```

The event order is part of the contract with the Wokwi scenarios: the `[T]` lines come out in exactly this order. `Button: cancelled` is logged by `ScreenManager::Apply()` before the events.

`ThemeFor(shown, lights)` is Error for errors (and later the oil alarms) and the lights theme otherwise; no saved theme preference (Q-05).
