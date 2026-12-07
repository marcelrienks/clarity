# v2.1 behavioural specification

What v2.1 adds or changes, as changes to the v2 specification in [../requirements.md](../requirements.md). Anything not mentioned here behaves as in v2. Where a rule depends on an open decision, the decision ID is given; the rule is the recommended option.

The parts marked (W) get a Wokwi check ([plan.md](plan.md#testing)).

## 1. Mount

1. The mount is a setting: `Cluster` (default) or `Dash` (Q-22). It is under Config, System.
2. The mount is read once at boot, after the settings load, and stays fixed until the next boot. Boot logs `[T] Mount: Cluster` or `[T] Mount: Dash` (W).
3. Choosing the other mount in Config saves it. If the save succeeded the device logs `[T] Mount change: restarting` and restarts at once; it boots in the new mount, with the splash if Show Splash is on (Q-23) (W). If the save failed, the device does not restart, the "Saving settings failed" warning shows, and the mount in use does not change.
4. A software restart for a mount change queues no reset warning and does not count towards the crash-loop guard (v2: a software restart is not an unexpected reset).
5. A device with no stored mount (every device updated from v2) runs as Cluster.

## 2. Display priority

| Priority | Source | Cluster | Dash |
|---|---|---|---|
| 1 | Any error entry | Error panel, Error theme | Same |
| 2 | Key present, key not present | Key panel (v2) | Ignored (Q-24) (W) |
| 3 | Lock | Lock panel (v2) | Ignored (Q-24) |
| style | Lights | Night on, Day off | Same |
| base | User screen | The current screen of the rotation | Same |

- "User panel" in v2 becomes "user screen": the screen of the rotation that is current. Config exit and restoration return to it, as v2 returns to the user panel.
- In the Dash mount the key and lock lines are not acted on at all: no override, no `[T] Override` line, no restoration step for them. They are still sampled.

## 3. Screens and the rotation

1. Each mount has a fixed list of screens it may show, in a fixed order ([screens.md](screens.md#catalogue)). Each screen is enabled or disabled by a toggle in Config, Screens; the enabled ones form the rotation (Q-25).
2. Cluster: Oil is home and always enabled; it has no toggle. The extra screens (Readout, Pressure, Temperature, Warm-up, Session) are off by default. With none enabled, the Cluster mount behaves exactly as v2 (W: the 9 v2 parts pass unchanged).
3. Dash: Oil, Readout, Pressure, Temperature, Warm-up and Session each have a toggle. Default enabled: Oil, Readout, Warm-up, Session. Turning off the last enabled screen is refused: the toggle stays on and `[T] Screens: last screen kept` is logged.
4. Each mount keeps its own set of toggles. Switching the mount and back restores them.
5. Disabling the screen that is shown does not change the screen while Config is open; Config exit then goes to home (Cluster: Oil; Dash: the first enabled screen).

## 4. Start screen

- Cluster: as v2. The Default Panel setting (Oil or Config) chooses the first panel, behind the splash if on. Key and lock at boot still show their panel at once.
- Dash: the first enabled screen in rotation order, behind the splash if on (Q-27). Default Panel is not shown in the Dash menu and not used. Key and lock at boot are ignored.

## 5. Buttons

| Where | Short press | Long press |
|---|---|---|
| Any screen (Oil and the new screens), either mount | Next enabled screen, wrapping; logs `[T] Screen: next` and then `Panel loaded: <name>` (W) | Open Config |
| A screen when it is the only one enabled (Cluster with no extras, or Dash with one screen) | Nothing (as v2's Oil panel) | Open Config |
| Splash, Key, Lock, Error, Config | As v2 | As v2 |

No screen has its own button action in v2.1 (Q-28).

## 6. Return to Oil (Cluster only)

- Setting `Return to Oil` under Screens: Off, 10, 30 or 60 s, default 30 s (Q-26). Not shown in the Dash menu.
- While an extra screen is shown and no press happens for that long, the Oil panel loads; logs `[T] Screen: auto return` (W).
- The timer restarts on every press. It does not run in Config, on the error panel, under a key or lock override, or on the splash. When one of those ends and an extra screen comes back, the timer starts again from zero.

## 7. Engine running and sessions

1. The engine counts as running once oil pressure has been at least 0.3 bar for 2 s, and as stopped once it has been below 0.2 bar for 5 s (Q-29). Logs `[T] Engine: running` and `[T] Engine: stopped`.
2. While no valid pressure reading exists, the engine cannot start running; a running engine stays running while the reading is invalid.
3. A session starts when the engine starts running and ends when it stops (Q-30). A new start resets the session.
4. Per session: run time; minimum and maximum pressure and temperature, collected from 10 s after the start.
5. Warm-up: the time from session start until the oil temperature first reaches the `Warm At` setting (60, 70, 80 or 90 °C, default 80 °C, under Oil Temp.; Q-31). Logs `[T] Warm-up: reached` once per session.
6. After the engine stops, the last session's values stay available until the next start. Nothing is saved to NVS; a power cycle starts with no session.
7. Sessions are tracked in both mounts, whichever panel is shown (as the sensors are sampled on every panel, Q-21).

## 8. Units

Every numeric value on a screen is shown in the Pressure Unit (bar with one decimal, PSI, kPa) and Temperature Unit (C, F) settings (Q-33). Gauge scales stay in bar and °C. The `[T] Pressure reading` and `[T] Temperature reading` lines stay in bar and °C.

## 9. Config

Changes to the menu in [../config.md](../config.md):

| Section | Field | Options | Default | Mounts | Effect |
|---|---|---|---|---|---|
| System | Mount | Cluster, Dash | Cluster | both | Saved, then restart (section 1) |
| System | Default Panel | Oil, Config | Oil | Cluster only | As v2 |
| Screens (new) | Oil | on, off (toggle) | on | Dash only | Rotation |
| Screens | Readout, Pressure, Temperature, Warm-up, Session | on, off (toggle) | Cluster off; Dash Readout, Warm-up, Session on | both | Rotation |
| Screens | Return to Oil | Off, 10 s, 30 s, 60 s | 30 s | Cluster only | Section 6 |
| Oil Temp. | Warm At | 60, 70, 80, 90 (°C) | 80 | both | Section 7 |
| Display | Night Brightness | 0% to 100% | 100% | both | Optional, Q-35 |

- Sections stay sorted by title: Button, Display, Oil Press., Oil Temp., Screens, Splash Scr., System, then About and Exit.
- A row that does not apply to the running mount is not shown. A section with no rows for the mount is not shown (none today).
- About gains a row `Mount: Cluster` or `Mount: Dash`, the mount in use.
- Every other rule of the v2 menu holds: saved and applied at once (except Mount, which restarts), Back rules (Q-09), row 0 highlighted.

## 10. Unchanged

Errors and the error panel, themes and their colours, sensing and the sensor warnings, the splash, the boot guard and fault screens, the button timing, the build envs.

## 11. New `[T]` lines

| Line | When |
|---|---|
| `Mount: %s` (`Cluster`, `Dash`) | Every boot, after settings load and before the first panel |
| `Mount change: restarting` | A mount change was saved; the restart follows |
| `Screen: next` | A short press moves the rotation |
| `Screen: auto return` | Return to Oil fired |
| `Screens: last screen kept` | A toggle that would leave the Dash rotation empty was refused |
| `Engine: running`, `Engine: stopped` | Engine state change (section 7) |
| `Warm-up: reached` | Oil reached Warm At in this session |

Each goes into `include/utilities/test_events.h`; a scenario that waits for one is changed in the same commit as the string (CLAUDE.md).
