# Clarity v2.1: two mounts

v2 replaces the oil pressure gauge in the car's instrument cluster. It replicates what the stock gauge position shows (the oil gauges, the key and lock warnings, the dash-light dimming) and adds accuracy and error reporting on top.

v2.1 adds a second way to install the same device: outside the cluster, most likely in its own round pod on top of the dashboard, in the spirit of the Porsche Sport Chrono clock. In that position the device no longer has to replicate anything the cluster already shows. It shows only new and extra screens, one of which is the oil pressure and temperature screen.

A device is installed in one place only: in the cluster or outside it, never both. The same firmware supports both. The installation is chosen with one setting, the **mount**:

| Mount | Where | Replicates the stock gauge | Key and lock notifications | Oil alarms | Screen order |
|---|---|---|---|---|---|
| Cluster (default) | In the cluster, over the stock oil pressure gauge | Yes: the Oil screen is always first and always on | Yes | Yes | Oil, any extra screens the user enables, Config |
| Dash | Outside the cluster (most likely a pod on the dashboard) | No | No | Yes | The screens the user enables, Config |

Which screens are enabled is the user's choice. **Config is a screen too**, always the last one and always on. A short press moves to the next screen. The device never changes screens by itself.

Everything the system puts on the display (the oil alarms, errors, and the key and lock warnings) is a **notification**: it shows over the screens by priority, a short press dismisses it and a long press dismisses them all. A dismissed key, lock or alarm notification comes back when its condition changes.

One button model on every screen, in both mounts: a short press moves on; a long press makes a screen that has actions (Config, Stopwatch, Lap Timer) **active**, so its presses belong to it, and a long press on a screen with no actions only flashes the mode ring. A ring at the edge of the display shows when a screen is active.

With the default settings a v2.1 device in the Cluster mount shows what v2 shows, plus the oil alarms. The button differs from v2: Config is reached with a short press from Oil and opened with a long press, instead of a long press on Oil.

## Documents

| File | Contents |
|---|---|
| [requirements.md](requirements.md) | What v2.1 does, as changes to [../requirements.md](../requirements.md) |
| [screens.md](screens.md) | Every screen, the mode ring and the oil alarm panel: purpose, layout, data, actions, which mount may show it |
| [decisions.md](decisions.md) | Agreed scope, and decisions `Q-22` to `Q-59`, each with options and the outcome |
| [plan.md](plan.md) | Work items `V-00` to `V-32`, in phases, with tests and verification |
| [architecture.md](architecture.md) | How it fits the v2 code: profile, screens, notifications, the navigator's press routing and pass order, alarms, sessions, timers, settings, the Wokwi inputs (V-00) |

## Status

Planned and specified, started 2026-12-07 on branch `v2.1` (from `v2` at `ad0312d`). Product reviews on 2026-12-07 and 2026-12-08, plan reviews on 2026-12-08 (Q-47 to Q-51) and 2026-12-09 (Q-52 to Q-57; Q-53 supersedes Q-49, Q-56 supersedes Q-47), and the docs completion of 2026-12-10 (Q-58, Q-59, Q-34 amended). Every product decision is agreed except Q-30 (when a session resets), which is deferred until the core of v2.1 is complete. Agreed decisions are in [../decisions.md](../decisions.md). Phase 0 is done: the Wokwi spike (V-31) and the architecture (V-00), both 2026-12-10. No firmware is implemented. Done so far: V-01 to V-05 (V-05's by-eye ring check is open, see plan.md). Next: V-30.

v2 is not merged yet. Its hardware checks (#57 to #63) are still open. `v2.1` should be rebased onto `v2` whenever `v2` changes, and should not merge before `v2` does.

## Terms

| Term | Meaning |
|---|---|
| Mount | Where the device is installed: `Cluster` or `Dash`. `Dash` means any install outside the cluster. A setting, read once at boot. |
| Profile | The fixed rules that follow from a mount: which notification sources apply, which screens are allowed and forced. Pure data in `lib/core`. |
| Screen | A panel the user can view by choice (Oil, Readout, Pressure, ..., Stopwatch, Lap Timer, Config). Notifications and the Splash are panels but not screens. |
| Notification | What the system puts over the screens, by priority: oil pressure low, oil temperature high, each error, key, lock (Q-46). Short press dismisses one, long press dismisses all. Every notification takes over any screen and deactivates an active one (Q-53). Any change of what is shown that a press did not cause cancels that press (Q-52, Q-58). |
| Held, latched | A held notification exists while its condition holds (key, lock, oil alarms) and, once dismissed, comes back when the condition clears and returns. A latched one (an error) exists until dismissed. |
| Screen order | The enabled screens of the current mount in a fixed order, then Config. A short press moves to the next. The device starts on the first. |
| View mode | How every screen is shown: a short press moves on. |
| Active mode | A screen with actions after a long press: its presses belong to it until it is deactivated (its own long press or Exit, or a notification). |
| Mode ring | A ring at the edge of the display: solid while active, a grey flash for "no actions". |
| Oil alarm | A held notification shown when oil pressure is below, or oil temperature above, a threshold the user sets. Both mounts. |
| Session | One engine run, from the engine starting to it stopping, detected from oil pressure. Reset rules are decided after the core of v2.1 (Q-30). |

## Goals

1. One firmware, one setting to choose the mount. No separate build per mount.
2. The Cluster mount stays a faithful replacement for the stock gauge: the Oil screen is always first and cannot be switched off.
3. The Dash mount shows only new and extra screens: the oil screen, larger and numeric oil readings, metrics that need time (warm-up, run time, session minimum and maximum), and timing screens (stopwatch and lap timer).
4. A dangerous oil pressure or temperature takes over the display in both mounts, whatever screen is shown.
5. One button model everywhere: short press moves on, long press activates; Config is reached like any other screen.
6. An install guide for both mounts ships with v2.1.
7. Everything that decides something stays in `lib/core` and is host-tested, as in v2.
8. The Wokwi suite stays green after every phase. Parts 1 and 8 are unchanged (part 1 runs a few seconds longer with the key and lock line hold, Q-50); parts 3, 4, 5, 6, 7 and 9 change only in how they open and leave Config, and part 2 in one step (dismiss all) (phase 1).

## Non-goals for v2.1

- More than one install per device, or two devices in one car sharing a sender.
- A different or larger display. The pod uses the same 240 x 240 GC9A01 (Q-32).
- Time of day. The ESP32 has no battery-backed clock, so a clock needs extra hardware (an RTC module or GPS).
- Inputs the board does not have: engine speed, road speed, acceleration, GPS. Laps are marked by hand.
- Logging sessions or laps to flash, or Bluetooth or Wi-Fi.
- A buzzer or warning-light output for the oil alarms (Q-40).
- A screen position indicator (page dots or a name label) (Q-25).
- Timers that run in the background while another screen is shown (Q-42).
- Key and lock warnings with the ignition off, and power from the key and lock signals (Q-41).
- The Dash pod itself (enclosure, bezel, mount, button position). The install guide covers fitting the device into a pod (Q-59).
