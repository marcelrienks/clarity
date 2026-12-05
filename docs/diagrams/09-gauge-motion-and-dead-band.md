# Gauge motion and dead-band

```mermaid
flowchart TD
  U["OemOilPanel::Update"] --> A{"gauge Animating() ? and has reading"}
  A -- "animating" --> SKIP["skip: no new target mid-animation"]
  A -- "idle" --> B["Gauge::AnimateTo(value)"]
  B --> C["GaugeMotion::Next(RoundToInt32(value))"]
  C --> D{"has_target_ ?"}
  D -- "no, first reading" --> E["animate from scale min<br/>from max if value above scale<br/>target_ = clamped"]
  D -- "yes" --> F{"|target - target_| less than deadband?"}
  F -- "yes" --> G["animate false: leave needle alone"]
  F -- "no" --> H["target_ = target<br/>animate from rest_ to target"]
  E --> I["ColourFor(InDanger(to))"]
  H --> I
  I --> J["lv_anim 750 ms on scale_, exec AnimExec, done AnimDone"]
  J --> K["AnimExec: MoveNeedle(value)<br/>3 needle sections + highlights<br/>spec.Position mirrors if reversed"]
  J --> L["AnimDone: motion_.Settled(current_value)<br/>rest_ = where the needle is"]
```

The dead-band is measured from the last *animated-to* value (`target_`), not from the displayed value, so slow drift cannot creep past it. `DeadbandUnits` = percent of scale span, at least 1; settings offer 1, 3 or 5 percent. The animation var is the scale object, so LVGL removes it when the screen is deleted.

| GaugeSpec | Pressure (left) | Temperature (right) |
|---|---|---|
| Icon | `oil_can_regular`, y offset -55 | `oil_temp_regular`, y offset +55 |
| Scale | 0 to 60 (0.1 bar units, 0 to 6.0 bar) | 0 to 120 degrees C |
| Danger zone | at or below 5 (0.5 bar), `danger_above` false | at or above 100 degrees C, `danger_above` true |
| Arc | rotation 210, sweep 120 | rotation 30, sweep 120, `reversed` true (mirrored) |
