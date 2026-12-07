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
  A["Report(now, level, fault, source, fmt)"] --> B["Expire(now) first"]
  B --> C["build ErrorInfo, vsnprintf message"]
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
  Listed --> Expired: Warning older than 10 s, Expire
  Listed --> Removed: DismissAt on Warning or Error
  Listed --> Acknowledged: DismissAt on Critical
  Acknowledged --> Cleared: Clear
  Listed --> Cleared: Clear
  Expired --> [*]
  Removed --> [*]
  Cleared --> [*]
```

**Entry lifecycle.** Time is passed in, so the log has no clock. A critical error is only marked acknowledged and stays until `Clear()`.

```mermaid
flowchart TD
  SP["Short press"] --> A["ErrorPanel::HandleShortPress<br/>log: short press, N active"]
  A --> B["index = NextToView:<br/>most severe not acknowledged, first on tie"]
  B --> C{"index valid?"}
  C -- "no" --> CE["return ClearErrors"]
  C -- "yes" --> D["log_.DismissAt(index)"]
  D --> E{"NextToView still valid?"}
  E -- "no" --> F["log_.Clear(), return ClearErrors"]
  E -- "yes" --> G["view_.Show(next), return None"]
  LP["Long press"] --> H["log: long press, clearing all<br/>log_.Clear()<br/>return ClearErrors"]
  CE --> R["Navigator: RequestRestoration"]
  F --> R
  H --> R
  ST["ErrorPanel::Update each pass"] --> V["ErrorView::Show(log, NextToView)<br/>returns early if log empty<br/>or revision and index unchanged"]
```

Warnings that expire while the panel is open do not close it: `Show()` draws nothing for an empty log, so the panel stays on its last entry until a press.
