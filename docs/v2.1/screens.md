# v2.1 screens

Every screen the user can view by choice, what it shows, which mount may show it and whether it has actions; the mode ring; and the notification panels, including the new oil alarm panel. The Key, Lock and Error panels look as in v2; their presses follow the notification rules ([requirements.md](requirements.md#3-notifications)). Notifications and the splash are not screens ([README.md](README.md#terms)).

Layouts are for the 240 x 240 round display (Q-32). Large numbers use the generated digits font at 56 px; a text wider than 190 px at 56 px uses the same font at 40 px instead (Q-34, measured in V-20). The tables below name the size each element starts from. The usable area is the inscribed circle; text stays within about 200 px of width at the centre line and less towards the top and bottom. The outer 6 px are kept free for the mode ring. Colours come from the active theme (Day, Night) exactly as the v2 panels do; danger colouring uses the alarm thresholds `Alarm Below` and `Alarm Above` (Q-40; defaults are the v2 values, pressure 0.5 bar and below, temperature 100 °C and above).

## Catalogue

Screen order is fixed (Q-25). The mask bit is the screen's bit in the stored enable mask. `SCREEN_ORDER` is append-only. Config has no bit: it is always enabled and always last (Q-43).

| Order | `PanelId` | Panel class | Shows | Actions | Cluster | Dash | Bit | Default on |
|---|---|---|---|---|---|---|---|---|
| 1 | `Oil` | `OemOilPanel` (v2) | Pressure and temperature gauges, side by side | none | always on, first | toggle | 0 | Cluster: always. Dash: yes |
| 2 | `Readout` | `ReadoutPanel` | Pressure and temperature as large numbers | none | toggle | toggle | 1 | Cluster: no. Dash: yes |
| 3 | `Pressure` | `PressurePanel` | One large pressure gauge with its number | none | toggle | toggle | 2 | no |
| 4 | `Temperature` | `TemperaturePanel` | One large temperature gauge with its number | none | toggle | toggle | 3 | no |
| 5 | `WarmUp` | `WarmUpPanel` | Time since engine start, progress to warm, time it took | none | toggle | toggle | 4 | Cluster: no. Dash: yes |
| 6 | `Session` | `SessionPanel` | Run time, session minimum and maximum | none | toggle | toggle | 5 | Cluster: no. Dash: yes |
| 7 | `Stopwatch` | `StopwatchPanel` | Stopwatch | yes | toggle | toggle | 6 | no |
| 8 | `LapTimer` | `LapTimerPanel` | Lap timer: current, last, best, lap number | yes | toggle | toggle | 7 | no |
| last | `Config` | `ConfigPanel` (v2, extended) | View: card. Active: the v2 menu | yes | always on, last | always on, last | none | always |

Default masks: Cluster `0b00000001` (Oil only; screen order Oil, Config), Dash `0b00110011` (Oil, Readout, Warm-up, Session; then Config).

Every screen in view mode: short press goes to the next screen (wrapping), long press activates it if it has actions, otherwise flashes the ring grey (Q-44).

## Shared rules

- **Values** come from `OilReadings` (v2), `SessionSnapshot` and the timer state (new), handed to the panel by value every pass, as v2 does for the Oil panel.
- **Units** follow Pressure Unit and Temperature Unit (Q-33): bar with one decimal, PSI and kPa with none; °C and °F with none. Conversion with `core::units.h`.
- **No value yet** (sensor not ready, `has_pressure` or `has_temperature` false): `--` in the text colour, never 0.
- **Implausible sender** (Q-48): numbers show `--`, as with no value yet; gauge needles hold the last good value (v2 rule). The warning goes to the error panel as in v2.
- **Number updates**: a number is redrawn only when its displayed text changes (compare the formatted string), so the label is not rebuilt every pass. The number has no dead-band of its own; the sensor filter (alpha 0.25) already smooths it. Gauges keep the v2 dead-band and 750 ms animation.
- **Theme change**: restyle in `Update()` when the theme id changed, like `OemOilPanel`.
- **Mode**: every screen loads in view mode and draws the mode ring for its mode.

## Mode ring

Shows the screen's mode at the edge of the display (Q-44), so it uses no layout space.

| Mode | Ring |
|---|---|
| View | None |
| Active | Solid ring, 4 px, in the theme's accent colour (the menu highlight colour), radius 116 to 120 px |
| No actions (long press on a screen without actions) | The same ring in grey, shown for about 0.5 s, then gone |

- One shared widget (`ModeRing`), drawn on top of the panel, so every screen gets it the same way.
- The Oil panel's gauge arcs reach close to the edge; the ring must not overlap their ticks. Checked by eye in phase 1 (V-05), with the ring radius or the gauge radius adjusted if needed.

## 1. Oil (v2, unchanged)

The v2 `OemOilPanel`: pressure gauge on the left (0 to 6.0 bar), temperature gauge on the right (0 to 120 °C), icons, danger colouring, needle animation. In the Cluster mount it is always the first screen. In the Dash mount it is one screen among the others. No actions.

## 2. Readout

The two values as large numbers. The main Dash screen. No actions.

```
            .-""""""""-.
         .'   OIL PRESS  '.
        /                  \
       |      3.4  bar      |
       |  ----------------  |
       |      92   °C       |
        \                  /
         '.   OIL TEMP   .'
            '-........-'
```

| Element | Font | Notes |
|---|---|---|
| Labels `OIL PRESS`, `OIL TEMP` | Montserrat 12 | Theme text colour, faint |
| Values | Digits font 56 px (Q-34; Montserrat 24 until V-20) | Danger colour when in the danger zone |
| Units | Montserrat 16 | Next to the value, baseline aligned |
| Divider | 2 px line, 160 px wide | Theme tick colour |

## 3. Pressure

One gauge for pressure only, larger than on the Oil panel, with its number in the centre. No actions.

```
            .-""""""""-.
         .' 2   3   4   '.
        / 1             5 \
       |0       ╲         6|
       |         ╲         |
       |        3.4        |
        \       bar        /
         '.             .'
            '-........-'
```

- Arc 270° (from 135° to 45°, clockwise), 0 to 6.0 bar in 0.1 bar units, major ticks every 1 bar with labels, danger zone 0 to `Alarm Below` (Q-40). Uses the v2 `Gauge` widget with a new `GaugeSpec` (`PRESSURE_FULL_GAUGE`); the widget may need a label option if it has none (V-21).
- Number: digits font 56 px, unit below in Montserrat 16. Shown in the selected unit; the scale stays in bar (Q-33).
- Needle: v2 `GaugeMotion` (dead-band from the pressure setting, 750 ms animation).

## 4. Temperature

As Pressure, for temperature: 0 to 120 °C on the scale (the v2 range), danger from `Alarm Above` (Q-40), ticks every 20 °C. `GaugeSpec` `TEMPERATURE_FULL_GAUGE`. Number in the selected unit. No actions.

## 5. Warm-up

How long the engine has run and how far the oil is from warm. No actions.

```
            .-""""""""-.
         .'   WARM-UP    '.
        /   ╭─────────╮    \
       |    │  04:12  │     |
       |    ╰─────────╯     |
       |   62 → 80 °C       |
        \  ▓▓▓▓▓▓▓░░░░     /
         '.             .'
            '-........-'
```

| State (from `SessionSnapshot`) | Shows |
|---|---|
| No session yet (engine never ran since power-on) | `WARM-UP`, `Start engine`, current temperature |
| Running, not warm | Time since engine start `mm:ss` (large), current and target temperature, progress arc from the temperature at engine start to `Warm At` |
| Running, warm | `WARM` and the time it took `mm:ss`, current temperature; arc full in the theme's normal colour |
| Stopped (last session) | Last values, the label `last run` |

- Large time: digits font 56 px. Over 99:59 shows `h:mm`.
- Progress arc: an `lv_arc` inside the mode ring, 0 to 100 % of (now - start temp) / (Warm At - start temp), clamped. A start temperature already at or above Warm At counts as warm at once with a time of `00:00`.

## 6. Session

The current (or last) engine run. No actions in v2.1 (a reset could become its action under Q-30).

```
            .-""""""""-.
         .'   SESSION    '.
        /    1:12:05       \
       |                    |
       |  P  1.2 - 5.1 bar  |
       |  T   71 - 104 °C   |
        \     running      /
         '.             .'
            '-........-'
```

| Element | Shows |
|---|---|
| Run time | `h:mm:ss` from engine start, digits font (56 px; 40 px if it does not fit, Q-34) |
| `P` row | Session minimum and maximum pressure in the selected unit |
| `T` row | Session minimum and maximum temperature in the selected unit |
| State | `running`, `last run` (engine stopped) or `no session yet` |

- Minimum and maximum are collected after the settle time (Q-30); until then the rows show `--`.
- A maximum in the danger zone (temperature) or a minimum in the danger zone (pressure, while running) is shown in the danger colour, so a past excursion is visible after the fact.

## 7. Stopwatch

Has actions (Q-42). Long press activates (and resets), short presses start and stop, long press deactivates (and stops).

```
            .-""""""""-.
         .'  STOPWATCH   '.
        /                  \
       |     02:47.3        |
       |                    |
       |      running       |
        \                  /
         '.  long: stop  .'
            '-........-'
```

| Element | Shows |
|---|---|
| Title | `STOPWATCH`, Montserrat 16 |
| Time | `mm:ss.t`; from one hour `h:mm:ss`. Digits font 56 px; 40 px for a format that does not fit (Q-34) |
| State | `hold for ready` (view, never run), `ready` (active, reset), `running`, `stopped` (active or view, after a stop) |
| Hint | View: `long: ready`. Active: `short: start/stop` or `long: stop` as fits. Montserrat 12 |

The time updates every pass while running; the label is redrawn only when the shown tenth changes.

## 8. Lap Timer

Has actions (Q-42). Long press activates (and resets), the first short press starts lap 1, each further short press marks a lap, long press deactivates (and stops).

```
            .-""""""""-.
         .'    LAP 7     '.
        /                  \
       |     1:23.4         |
       |                    |
       |  LAST   1:24.1     |
        \ BEST   1:21.9    /
         '.             .'
            '-........-'
```

| Element | Shows |
|---|---|
| Lap number | `LAP n`, the lap in progress (or the last one started, once stopped) |
| Current lap | `m:ss.t`; `mm:ss.t` from 10 minutes; `h:mm:ss` from one hour (as the Stopwatch). Digits font 56 px; 40 px for a format that does not fit (Q-34) |
| `LAST` | The last completed lap, `--` before the first, same format |
| `BEST` | The fastest completed lap, `--` before the first; the theme's accent colour |
| State | `hold for ready` (view, never run), `ready` (active, reset), running (no label), `stopped` |

A lap in progress when the timer stops stays on screen as the current lap but is not counted (requirements section 5 item 5).

## Config screen

Always the last screen (Q-43). Has actions.

**View mode**: a card.

```
            .-""""""""-.
         .'             '.
        /       ⚙          \
       |                    |
       |     SETTINGS       |
       |                    |
        \    long: open    /
         '.             .'
            '-........-'
```

| Element | Notes |
|---|---|
| Icon | A gear icon (new asset under `src/icons`, generated like the existing icons), theme text colour |
| Title | `SETTINGS`, Montserrat 24 |
| Hint | `long: open`, Montserrat 12 |

**Active mode**: the v2 Config menu (five-row menu wheel, title, hint `Short: Next | Long: Select`), with the mode ring. Exit, or Back from the main menu, returns to the card.

## Notification panels

Notifications are not screens (Q-46): they have no view or active mode and no mode ring. Short press dismisses the one shown, long press dismisses all ([requirements.md](requirements.md#33-dismissing)). Each kind keeps its own panel class.

| Notification | Panel | Look |
|---|---|---|
| Oil pressure low, oil temperature high | `OilAlarmPanel` (new) | Below |
| Error entry | `ErrorPanel` (v2) | As v2, with the count `errors: N`; hint `short: next, long: all` (v2: `long: exit`) |
| Key present, key not present | `KeyPanel` (v2) | As v2: key icon, green when present, red when not; new hint `short: hide, long: all` |
| Lock | `LockPanel` (v2) | As v2: lock icon, red; new hint `short: hide, long: all` |

Only the error panel shows a count. Every hint is Montserrat 12 at the bottom, in the same place on each panel.

### Oil alarm panel

Shown in both mounts when an oil alarm fires (requirements section 4), in the Error theme, with the backlight at least 50 % (Q-51). One alarm per panel; with both active, pressure first.

```
            .-""""""""-.
         .'  OIL PRESSURE '.
        /                  \
       |      0.2  bar      |
       |        LOW         |
       |                    |
        \ short: ok, long: all/
         '.             .'
            '-........-'
```

| Element | Notes |
|---|---|
| Label | `OIL PRESSURE` or `OIL TEMP`, Montserrat 16 |
| Value | Digits font 56 px (Montserrat 24 until V-20), in the selected unit, live; `--` while the sender is implausible (Q-48) |
| State | `LOW` (pressure) or `HIGH` (temperature) |
| Hint | `short: ok, long: all`, Montserrat 12 |
| Icon | The v2 oil can (pressure) or oil temperature icon, red |

## Later screens (not in v2.1)

| Screen | Needs |
|---|---|
| Clock | Time of day: an RTC module with a backup cell, or GPS |
| Oil pressure at hot idle | Engine speed or a reliable idle detection; with oil pressure only it is guesswork |
| History graph of the last minutes | Fixed ring buffer in RAM (no flash), `lv_chart`; possible but not planned |
| Battery voltage | An ADC input with a divider (hardware change) |
| Lap list | The last N laps, scrolled in active mode; v2.1 keeps current, last and best only |
