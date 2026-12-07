# Navigation: `core::Navigator`

All panel transition decisions. No LVGL, no logging, no time. It returns a `NavStep`; `ScreenManager` performs it. Later requests in one pass replace earlier ones, so at most one panel loads per pass.

```mermaid
flowchart TD
  START["Step(vehicle, errors_active, splash_finished)"] --> K["key_ = ResolveDisplay(vehicle).key"]
  K --> R1{"splash running and finished?"}
  R1 -- "yes" --> R1a["next = Request(splash_target_)"]
  R1 -- "no" --> R2
  R1a --> R2
  R2{"pending intent<br/>std::exchange to None"}
  R2 -- "OpenConfig" --> I1["next = Request(Config)"]
  R2 -- "ExitConfig" --> I2["next = Request(user_panel_)"]
  R2 -- "ClearErrors" --> I3["next = RequestRestoration"]
  R2 -- "None" --> R3
  I1 --> R3
  I2 --> R3
  I3 --> R3
  R3{"current_ is Error?"}
  R3 -- "yes" --> E1["vehicle_ = vehicle<br/>remember lines, act on them at restoration"]
  R3 -- "no" --> T1["ApplyTheme: Lights on/off event<br/>ApplyTheme event with EffectiveTheme"]
  T1 --> R4{"splash running?"}
  R4 -- "yes" --> ERRCHK
  R4 -- "no" --> D1["request = ResolveDisplay(vehicle, false)"]
  D1 --> D2{"request differs from applied_?"}
  D2 -- "yes, none left" --> D3["NoteDeactivated events<br/>next = RequestRestoration"]
  D2 -- "yes, override" --> D4["next = RequestOverride<br/>Activate event + Request(Key or Lock)"]
  D2 -- "no" --> D5{"override held and one line cleared?"}
  D5 -- "yes" --> D4
  D5 -- "no" --> D6["vehicle_ = vehicle"]
  D3 --> D6
  D4 --> D6
  D6 --> ERRCHK
  E1 --> ERRCHK
  ERRCHK{"not splash and errors_active<br/>and current_ not Error?"}
  ERRCHK -- "yes" --> EE["event ErrorOccurred<br/>next = Request(Error)"]
  ERRCHK -- "no" --> PERF
  EE --> PERF["Perform(next, step)"]
  PERF --> OUT{"kind"}
  OUT -- "Load" --> LD["Load(panel): current_, step.load, step.key"]
  OUT -- "Restore" --> RS["Restore(step)"]
  OUT -- "None" --> DONE["return NavStep"]
  LD --> DONE
  RS --> DONE
```

Rule order, top to bottom: splash target, intent, vehicle lines (key present over key not present over lock), error panel tracking, pending errors, restoration. The splash defers every override including in the pass it finishes (Q-06). Config is modal over the user panel, so exit and restoration both return to `user_panel_`.

```mermaid
flowchart TD
  RS["Restore(step)"] --> A["applied_ = ResolveDisplay(vehicle_, false)<br/>key_ = applied_.key<br/>ApplyTheme(vehicle_)"]
  A --> Q{"override still active?"}
  Q -- "yes" --> Y["RequestOverride<br/>event ActiveTriggerFound<br/>Load Key or Lock"]
  Q -- "no" --> N["event RestoringToUserPanel<br/>Load(user_panel_), no splash"]
```

**Restoration is always direct.** The splash only runs at startup. The lights theme replaces Error before the next panel loads.

```mermaid
flowchart LR
  subgraph rd["ResolveDisplay(inputs, errors_active)"]
    direction TB
    r1{"errors_active"} -- "yes" --> o1["Error"]
    r1 -- "no" --> r2{"key_present"}
    r2 -- "yes" --> o2["Key, Present"]
    r2 -- "no" --> r3{"key_not_present"}
    r3 -- "yes" --> o3["Key, NotPresent"]
    r3 -- "no" --> r4{"lock"}
    r4 -- "yes" --> o4["Lock"]
    r4 -- "no" --> o5["None: show user panel"]
  end
  subgraph et["EffectiveTheme(request, inputs)"]
    direction TB
    t1{"request is Error"} -- "yes" --> th1["ThemeId Error"]
    t1 -- "no" --> t2{"lights on"}
    t2 -- "yes" --> th2["Night"]
    t2 -- "no" --> th3["Day"]
  end
```

Both are stateless. The navigator always passes `errors_active = false` and handles pending errors itself, so it only ever applies Day or Night; `ScreenManager::Load()` applies Error when the error panel loads. No saved theme preference (Q-05).

```mermaid
flowchart LR
  subgraph NS["NavStep returned by Step and Begin"]
    direction TB
    ev["events[32] + count<br/>NavEventKind: Request, LightsOn, LightsOff, ApplyTheme,<br/>KeyPresentActivate, KeyNotPresentActivate, LockEngagedActivate,<br/>KeyPresentDeactivate, KeyNotPresentDeactivate, LockDisengagedDeactivate,<br/>ErrorOccurred, ActiveTriggerFound, RestoringToUserPanel"]
    ld["load flag + panel + key (KeyState)"]
  end
  NS --> EX["ScreenManager::Execute"]
  EX --> H1["Handle each event in order"]
  H1 --> H2["log_t lines or Theme::Apply(event.theme)"]
  EX --> H3["if load: Load(panel, key)"]
```

The event order is part of the contract with the Wokwi scenarios: the `[T]` lines come out in exactly this order.
