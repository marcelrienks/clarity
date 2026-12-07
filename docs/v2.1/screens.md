# v2.1 screens

Every screen the user can view by choice, what it shows and which mount may show it, and the new oil alarm panel. Overrides (Key, Lock), Error, Config and Splash are unchanged from v2. They and the oil alarm panel are not screens in this sense ([README.md](README.md#terms)).

Layouts are for the 240 x 240 round display (Q-32). The usable area is the inscribed circle; text stays within about 200 px of width at the centre line and less towards the top and bottom. Colours come from the active theme (Day, Night) exactly as the v2 panels do; danger colouring uses the alarm thresholds `Alarm Below` and `Alarm Above` (Q-40; defaults are the v2 values, pressure 0.5 bar and below, temperature 100 °C and above).

## Catalogue

Screen order is fixed (Q-25). The mask bit is the screen's bit in the stored enable mask.

| Order | `PanelId` | Panel class | Shows | Cluster | Dash | Bit | Default on |
|---|---|---|---|---|---|---|---|
| 1 | `Oil` | `OemOilPanel` (v2) | Pressure and temperature gauges, side by side | home, always on | toggle | 0 | Cluster: always. Dash: yes |
| 2 | `Readout` | `ReadoutPanel` | Pressure and temperature as large numbers | extra | toggle | 1 | Cluster: no. Dash: yes |
| 3 | `Pressure` | `PressurePanel` | One large pressure gauge with its number | extra | toggle | 2 | no |
| 4 | `Temperature` | `TemperaturePanel` | One large temperature gauge with its number | extra | toggle | 3 | no |
| 5 | `WarmUp` | `WarmUpPanel` | Time since engine start, progress to warm, time it took | extra | toggle | 4 | Cluster: no. Dash: yes |
| 6 | `Session` | `SessionPanel` | Run time, session minimum and maximum | extra | toggle | 5 | Cluster: no. Dash: yes |

Default masks: Cluster `0b000001` (Oil only, so v2 behaviour), Dash `0b110011` (Oil, Readout, Warm-up, Session).

Every screen: short press goes to the next enabled screen (wrapping), long press opens Config (Q-28). None has its own button action until the timing screens (phase 6).

The timing screens (stopwatch, lap timer) take the next order positions and mask bits once Q-28 and Q-42 are agreed.

## Shared rules

- **Values** come from `OilReadings` (v2) and `SessionSnapshot` (new, [architecture.md](architecture.md#metrics)), handed to the panel by value every pass, as v2 does for the Oil panel.
- **Units** follow Pressure Unit and Temperature Unit (Q-33): bar with one decimal, PSI and kPa with none; °C and °F with none. Conversion with `core::units.h`.
- **No value yet** (sensor not ready, `has_pressure` or `has_temperature` false): `--` in the text colour, never 0.
- **Implausible sender**: the sensor holds its last good value (v2 rule), so the screen shows that value; the warning goes to the error panel as in v2.
- **Number updates**: a number is redrawn only when its displayed text changes (compare the formatted string), so the label is not rebuilt every pass. The number has no dead-band of its own; the sensor filter (alpha 0.25) already smooths it. Gauges keep the v2 dead-band and 750 ms animation.
- **Theme change**: restyle in `Update()` when the theme id changed, like `OemOilPanel`.

## 1. Oil (v2, unchanged)

The v2 `OemOilPanel`: pressure gauge on the left (0 to 6.0 bar), temperature gauge on the right (0 to 120 °C), icons, danger colouring, needle animation. In the Cluster mount it is home. In the Dash mount it is one screen among the others.

## 2. Readout

The two values as large numbers. The main Dash screen.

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
| Values | Digits font 56 px (Q-34) | Danger colour when in the danger zone |
| Units | Montserrat 16 | Next to the value, baseline aligned |
| Divider | 2 px line, 160 px wide | Theme tick colour |

## 3. Pressure

One gauge for pressure only, larger than on the Oil panel, with its number in the centre.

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

- Arc 270° (from 135° to 45°, clockwise), 0 to 6.0 bar in 0.1 bar units, major ticks every 1 bar with labels, danger zone 0 to `Alarm Below` (Q-40). Uses the v2 `Gauge` widget with a new `GaugeSpec` (`PRESSURE_FULL_GAUGE`); the widget may need a label option if it has none (V-17).
- Number: digits font 56 px, unit below in Montserrat 16. Shown in the selected unit; the scale stays in bar (Q-33).
- Needle: v2 `GaugeMotion` (dead-band from the pressure setting, 750 ms animation).

## 4. Temperature

As Pressure, for temperature: 0 to 120 °C on the scale (the v2 range), danger from `Alarm Above` (Q-40), ticks every 20 °C. `GaugeSpec` `TEMPERATURE_FULL_GAUGE`. Number in the selected unit.

## 5. Warm-up

How long the engine has run and how far the oil is from warm.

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
- Progress arc: an `lv_arc` around the edge, 0 to 100 % of (now - start temp) / (Warm At - start temp), clamped. A start temperature already at or above Warm At counts as warm at once with a time of `00:00`.

## 6. Session

The current (or last) engine run.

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
| Run time | `h:mm:ss` from engine start, digits font 40 px (or 56 px if it fits) |
| `P` row | Session minimum and maximum pressure in the selected unit |
| `T` row | Session minimum and maximum temperature in the selected unit |
| State | `running`, `last run` (engine stopped) or `no session yet` |

- Minimum and maximum are collected after the settle time (Q-30); until then the rows show `--`.
- A maximum in the danger zone (temperature) or a minimum in the danger zone (pressure, while running) is shown in the danger colour, so a past excursion is visible after the fact.

## Oil alarm panel

Not a screen: an override, shown in both mounts when an oil alarm fires (requirements section 3), in the Error theme.

```
            .-""""""""-.
         .'  OIL PRESSURE '.
        /                  \
       |      0.2  bar      |
       |        LOW         |
       |                    |
        \  press: acknowledge/
         '.             .'
            '-........-'
```

| Element | Notes |
|---|---|
| Label | `OIL PRESSURE` or `OIL TEMP`, Montserrat 16 |
| Value | Digits font 56 px (Montserrat 24 until V-16), in the selected unit, live |
| State | `LOW` (pressure) or `HIGH` (temperature) |
| Both alarms | Two smaller rows, pressure first: `P 0.2 bar LOW`, `T 118 °C HIGH` |
| Hint | `press: acknowledge`, Montserrat 12 |
| Icon | The v2 oil can (pressure) or oil temperature icon, red |

## Timing screens (phase 6)

Required in v2.1 ([decisions.md](decisions.md#scope-agreed-2026-12-07)). At least a stopwatch and a lap timer, Sport Chrono style. Layouts are drawn once Q-28 (button grammar) and Q-42 (what they do) are agreed.

## Later screens (not in v2.1)

| Screen | Needs |
|---|---|
| Clock | Time of day: an RTC module with a backup cell, or GPS |
| Oil pressure at hot idle | Engine speed or a reliable idle detection; with oil pressure only it is guesswork |
| History graph of the last minutes | Fixed ring buffer in RAM (no flash), `lv_chart`; possible but not planned |
| Battery voltage | An ADC input with a divider (hardware change) |
