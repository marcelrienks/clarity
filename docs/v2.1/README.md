# Clarity v2.1: two mounts

v2 replaces the oil pressure gauge in the car's instrument cluster. It replicates what the stock gauge position shows (the oil gauges, the key and lock warnings, the dash-light dimming) and adds accuracy and error reporting on top.

v2.1 adds a second way to install the same device: in its own round pod on top of the dashboard, in the spirit of the Porsche Sport Chrono clock. In that position the device no longer has to replicate anything the cluster already shows. It is free to show only oil data and new metrics.

The same firmware supports both. The installation is chosen with one setting, the **mount**:

| Mount | Where | Replicates the stock gauge | Overrides (key, lock) | Screens |
|---|---|---|---|---|
| Cluster (default) | In the cluster, over the stock oil pressure gauge | Yes: the Oil panel is home and always present | Yes, exactly as v2 | Oil, plus any extra screens the user enables |
| Dash | Separate pod on top of the dashboard | No | No | Only the screens the user enables, from the metric screens |

With the default settings a v2.1 device in the Cluster mount behaves exactly like v2. Nothing changes until the user enables an extra screen or switches the mount.

## Documents

| File | Contents |
|---|---|
| [requirements.md](requirements.md) | What v2.1 does, as changes to [../requirements.md](../requirements.md) |
| [architecture.md](architecture.md) | How it fits the v2 code: mount, profile, screen rotation, metrics, settings, menu, restart |
| [screens.md](screens.md) | Every screen: purpose, layout, data, which mount may show it |
| [decisions.md](decisions.md) | Open decisions `Q-22` to `Q-35`, each with options and a recommendation |
| [plan.md](plan.md) | Work items `V-01` onwards, in phases, with tests and verification |

## Status

Proposal, written 2026-12-07 on branch `v2.1` (from `v2` at `ad0312d`). Nothing is implemented. Every behaviour change waits for its `Q-` decision (see CLAUDE.md); agreed decisions move to [../decisions.md](../decisions.md).

v2 is not merged yet. Its hardware checks (#57 to #63) are still open. `v2.1` should be rebased onto `v2` whenever `v2` changes, and should not merge before `v2` does.

## Terms

| Term | Meaning |
|---|---|
| Mount | Where the device is installed: `Cluster` or `Dash`. A setting, read once at boot. |
| Profile | The fixed rules that follow from a mount: which overrides apply, which screens are allowed, what home is. Pure data in `lib/core`. |
| Screen | A panel the user can view by choice (Oil, Readout, Pressure, ...). Overrides, Error, Config and Splash are panels but not screens. |
| Rotation | The enabled screens of the current mount, in a fixed order. A short press moves to the next. |
| Home | The screen the rotation starts on. Cluster: Oil. Dash: the first enabled screen. |
| Session | One engine run, from the engine starting to it stopping, detected from oil pressure. |

## Goals

1. One firmware, one setting to choose the mount. No separate build per mount.
2. The Cluster mount stays a faithful replacement for the stock gauge. Its home screen cannot be switched off.
3. The Dash mount shows only what is new or better: larger and numeric oil readings, and metrics that need time (warm-up, run time, session minimum and maximum).
4. Everything that decides something stays in `lib/core` and is host-tested, as in v2.
5. The 9 existing Wokwi parts keep passing unchanged, because the default mount is Cluster with no extras.

## Non-goals for v2.1

- A different or larger display. The pod uses the same 240 x 240 GC9A01 (see Q-32).
- Time of day. The ESP32 has no battery-backed clock, so a clock needs extra hardware (an RTC module or GPS).
- Inputs the board does not have: engine speed, road speed, acceleration, GPS.
- Logging sessions to flash, or Bluetooth or Wi-Fi.
- A stopwatch or lap timer. It needs a button grammar decision first (Q-28) and is planned as an optional last phase.
