# Clarity v2.1: two mounts

v2 replaces the oil pressure gauge in the car's instrument cluster. It replicates what the stock gauge position shows (the oil gauges, the key and lock warnings, the dash-light dimming) and adds accuracy and error reporting on top.

v2.1 adds a second way to install the same device: outside the cluster, most likely in its own round pod on top of the dashboard, in the spirit of the Porsche Sport Chrono clock. In that position the device no longer has to replicate anything the cluster already shows. It shows only new and extra screens, one of which is the oil pressure and temperature screen.

A device is installed in one place only: in the cluster or outside it, never both. The same firmware supports both. The installation is chosen with one setting, the **mount**:

| Mount | Where | Replicates the stock gauge | Key and lock overrides | Oil alarms | Screens |
|---|---|---|---|---|---|
| Cluster (default) | In the cluster, over the stock oil pressure gauge | Yes: the Oil screen is home and always present | Yes, as v2 | Yes | Oil, plus any extra screens the user enables |
| Dash | Outside the cluster (most likely a pod on the dashboard) | No | No | Yes | Only the screens the user enables |

With the default settings a v2.1 device in the Cluster mount behaves like v2, plus the oil alarms. The other changes only apply once the user enables an extra screen or switches the mount.

Which screens are enabled is the user's choice. A short press moves to the next enabled screen. The device never changes screens by itself, except for the overrides (oil alarms, errors, key, lock).

## Documents

| File | Contents |
|---|---|
| [requirements.md](requirements.md) | What v2.1 does, as changes to [../requirements.md](../requirements.md) |
| [screens.md](screens.md) | Every screen and the oil alarm panel: purpose, layout, data, which mount may show it |
| [decisions.md](decisions.md) | Agreed scope, and decisions `Q-22` to `Q-42`, each with options and a recommendation |
| [plan.md](plan.md) | Work items `V-01` onwards, in phases, with tests and verification |
| [architecture.md](architecture.md) | How it fits the v2 code. Written before the 2026-12-07 product review; revised once the product decisions are agreed |

## Status

Proposal, started 2026-12-07 on branch `v2.1` (from `v2` at `ad0312d`). Product review on 2026-12-07: scope and Q-22, Q-23, Q-24, Q-26 and Q-36 agreed ([decisions.md](decisions.md)). Nothing is implemented. Every behaviour change waits for its `Q-` decision (see CLAUDE.md); agreed decisions move to [../decisions.md](../decisions.md).

v2 is not merged yet. Its hardware checks (#57 to #63) are still open. `v2.1` should be rebased onto `v2` whenever `v2` changes, and should not merge before `v2` does.

## Terms

| Term | Meaning |
|---|---|
| Mount | Where the device is installed: `Cluster` or `Dash`. `Dash` means any install outside the cluster. A setting, read once at boot. |
| Profile | The fixed rules that follow from a mount: which overrides apply, which screens are allowed, what home is. Pure data in `lib/core`. |
| Screen | A panel the user can view by choice (Oil, Readout, Pressure, ...). Overrides, Oil alarm, Error, Config and Splash are panels but not screens. |
| Screen order | The enabled screens of the current mount, in a fixed order. A short press moves to the next. |
| Home | The screen the device starts on. Cluster: Oil. Dash: the first enabled screen. |
| Oil alarm | An override shown when oil pressure is below, or oil temperature above, a threshold the user sets. Both mounts. |
| Session | One engine run, from the engine starting to it stopping, detected from oil pressure. Reset rules are decided after the core of v2.1 (Q-30). |

## Goals

1. One firmware, one setting to choose the mount. No separate build per mount.
2. The Cluster mount stays a faithful replacement for the stock gauge. Its home screen cannot be switched off.
3. The Dash mount shows only new and extra screens: the oil screen, larger and numeric oil readings, metrics that need time (warm-up, run time, session minimum and maximum), and timing screens (stopwatch and lap timer).
4. A dangerous oil pressure or temperature takes over the display in both mounts, whatever screen is shown.
5. An install guide for both mounts ships with v2.1.
6. Everything that decides something stays in `lib/core` and is host-tested, as in v2.
7. The 9 existing Wokwi parts keep passing unchanged, as long as the default oil readings in the simulator do not trigger an alarm (to be checked, [plan.md](plan.md#risks)).

## Non-goals for v2.1

- More than one install per device, or two devices in one car sharing a sender.
- A different or larger display. The pod uses the same 240 x 240 GC9A01 (see Q-32).
- Time of day. The ESP32 has no battery-backed clock, so a clock needs extra hardware (an RTC module or GPS).
- Inputs the board does not have: engine speed, road speed, acceleration, GPS.
- Logging sessions to flash, or Bluetooth or Wi-Fi.
- Key and lock warnings with the ignition off. Powered from the ignition, the device cannot show them then. This is an accepted limit; powering the device from the key and lock signals is investigated in Q-41.
