# Error pipeline

```mermaid
flowchart LR
  subgraph rep["Reporters"]
    direction TB
    r1["SettingsService: erased, NvsUnavailable, NvsWriteFailed"]
    r2["App::Begin: UnexpectedReset warning"]
    r3["OilPressureSensor / OilTemperatureSensor: SensorImplausible"]
    r4["Debug button GPIO 34: warning, error, critical"]
    r5["test_inject: one Error on GPIO 34 edge"]
    r6["App::Begin: display init Critical, never shown"]
  end
  RE["ReportError(log, level, fault, source, message)<br/>log_e + log_t Error reported"]
  DIR["ErrorLog::Report called directly<br/>no log_e, no log_t line"]
  EL["core::ErrorLog<br/>10 entries, 128 char message<br/>Revision counter"]
  NAVQ["App::Tick: errors_.HasActive()"]
  NV["Navigator::Step: ErrorOccurred, load Error panel"]
  EP["ErrorPanel + ErrorView"]
  r1 --> RE
  r4 --> RE
  r5 --> RE
  r6 --> RE
  r2 --> DIR
  r3 --> DIR
  RE --> EL
  DIR --> EL
  EL --> NAVQ --> NV --> EP
  EP -- "reads log directly" --> EL
```

Any entry, a warning included, brings up the error panel once the splash is done. The `Fault` code is for diagnostics; nothing branches on it.

```mermaid
flowchart TD
  A["Report(now, level, fault, source, fmt)"] --> C["build ErrorInfo with a new serial, vsnprintf message"]
  C --> D{"count_ == 10 ?"}
  D -- "no" --> G["append, ++revision_, return true"]
  D -- "yes" --> E["victim = lowest level, oldest first"]
  E --> F{"incoming level below victim?"}
  F -- "yes" --> X["drop incoming, return false"]
  F -- "no" --> H["RemoveAt(victim), append, ++revision_"]
```

**Report when full.** Least important goes: lowest severity, then oldest. The new entry can itself be dropped, so a log full of errors rejects a warning.

```mermaid
stateDiagram-v2
  [*] --> Listed: Report accepted
  Listed --> Shown: MarkShown, sets shown_at once
  Shown --> Expired: Warning 3 s, Error 5 s after shown_at, Expire
  Listed --> Removed: RemoveSerial, a press
  Shown --> Removed: RemoveSerial, a press
  Listed --> Cleared: Clear
  Shown --> Cleared: Clear
  Expired --> [*]
  Removed --> [*]
  Cleared --> [*]
```

**Entry lifecycle.** Time is passed in, so the log has no clock. An entry expires only after it has shown; a critical entry never expires and leaves on a press or `Clear()`.

```mermaid
flowchart TD
  SP["Short press on the error notification"] --> A["Navigator: event ErrorDismissed (log: short press, N active)<br/>Notifications::Dismiss: log_.RemoveSerial(shown serial)"]
  A --> E["Top() again in the same pass:<br/>next error (no load, panel redraws), key, lock or the screen"]
  LP["Long press"] --> H["Navigator: event ErrorPanelLongPress (log: long press, clearing all)<br/>DismissAll: log_.Clear() and every held source dismissed<br/>event DismissedAll"]
  H --> E
  ST["ScreenManager::Apply each pass"] --> M["MarkShown(shown serial, now)"]
  UP["ErrorPanel::Update each pass"] --> V["ErrorView::Show(log, Top)<br/>returns early if log empty<br/>or revision and index unchanged"]
```

When the last entry expires while the panel is open, the shown notification changes without a press: the navigator shows the next notification or the screen, and cancels a press in progress.
