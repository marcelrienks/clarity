# Input pipeline

```mermaid
flowchart LR
  PINS["Raw pins<br/>RawInputs struct"] --> D1["DebouncedInput key_present<br/>30 ms"]
  PINS --> D2["DebouncedInput key_not_present<br/>30 ms"]
  PINS --> D3["DebouncedInput lock<br/>30 ms"]
  PINS --> D4["DebouncedInput lights<br/>30 ms"]
  PINS --> D5["DebouncedInput button<br/>20, 50 or 100 ms from settings"]
  PINS --> DE["debug line: 3 consecutive high samples<br/>rising edge, high at Begin is not an edge"]
  D1 --> V["VehicleInputs<br/>key_present, key_not_present, lock, lights"]
  D2 --> V
  D3 --> V
  D4 --> V
  D5 --> FSM["ButtonFsm<br/>min short 50 ms<br/>long press 1000 to 3000 ms"]
  FSM --> BE["ButtonEvent: None, Short, Long"]
  DE --> EDGE["DebugErrorEdge()"]
  V --> NAVV["Navigator::Step"]
  BE --> PANEL["ScreenManager::Apply, press with PressStart()<br/>Navigator routes it; CancelPress() when the step cancels it"]
  EDGE --> DBG["ReportDebugErrors"]
```

`DebouncedInput` is stable-for-N-ms. Its first sample seeds the state directly so a key or lock active at boot is seen at once and can skip the splash. Elapsed time uses unsigned subtraction, correct across the 32-bit millisecond wrap.

```mermaid
stateDiagram-v2
  [*] --> Idle
  Idle --> Pressed: pressed, record pressed_at
  Pressed --> LongFired: held at least long_press_ms and still pressed, emit Long
  Pressed --> Idle: held at least long_press_ms and released, emit Long
  Pressed --> Idle: released, held at least min_short_ms, emit Short
  Pressed --> Idle: released too early, emit None
  LongFired --> Idle: released, emit None
```

**ButtonFsm.** A short press is emitted on release. A long press fires once while held. Thresholds apply to a press already in progress.

```mermaid
stateDiagram-v2
  [*] --> Unseeded
  Unseeded --> Stable: first Sample seeds state = candidate = raw
  Stable --> Candidate: raw differs from state, since = now
  Candidate --> Candidate: raw changes again, since = now
  Candidate --> Stable: raw back to state
  Candidate --> Accepted: now - since at least stable_ms
  Accepted --> Stable: state = candidate, Changed true for this call
```

**DebouncedInput.** `SetStableMs()` mid-wait re-judges the pending change against the new period.
