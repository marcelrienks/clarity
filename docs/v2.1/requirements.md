# v2.1 behavioural specification

What v2.1 adds or changes, as changes to the v2 specification in [../requirements.md](../requirements.md). Anything not mentioned here behaves as in v2. Where a rule depends on an open decision, the decision ID is given; the rule is the recommended option.

The parts marked (W) get a Wokwi check ([plan.md](plan.md#testing)).

## 1. Mount

1. The mount is a setting: `Cluster` (default) or `Dash` (Q-22, agreed). It is under Config, System. A device is installed in one place only.
2. The mount is read once at boot, after the settings load, and stays fixed until the next boot. Boot logs `[T] Mount: Cluster` or `[T] Mount: Dash` (W).
3. Choosing the other mount in Config does not save it straight away. It opens a confirmation (section 1a). Choosing the mount already in use changes nothing.
4. On confirm, the device saves the mount. If the save succeeded it logs `[T] Mount change: restarting` and restarts at once; it boots in the new mount, with the splash if Show Splash is on (Q-23, agreed) (W). If the save failed, the device does not restart, the "Saving settings failed" warning shows, and the mount in use does not change.
5. A software restart for a mount change queues no reset warning and does not count towards the crash-loop guard (v2: a software restart is not an unexpected reset).
6. A device with no stored mount (every device updated from v2) runs as Cluster.

### 1a. Mount confirmation

The confirmation is a Config view, drawn so it cannot be mistaken for an ordinary option list (W):

- Title `Change mount?`, in the warning colour (the `WARN` colour of the error panel).
- A highlighted block, with a warning-colour border and text, that says what changes:

| Change | Block text |
|---|---|
| Cluster to Dash | `DASH: key and lock warnings off. Screens: your Dash set.` |
| Dash to Cluster | `CLUSTER: key and lock warnings on. Oil screen is home.` |

- Two rows: `Cancel` and `Restart as Dash` (or `Restart as Cluster`). `Cancel` is row 0 and highlighted when the view opens, so a careless long press cancels.
- Short press moves between the two rows. Long press on `Cancel` returns to the System section, saves nothing and logs `[T] Mount change: cancelled`. Long press on `Restart as ...` continues with section 1 item 4.
- An override (oil alarm, error, key, lock) during the confirmation closes Config as in v2. Nothing is saved.

## 2. Display priority

| Priority | Source | Cluster | Dash |
|---|---|---|---|
| 1 | Oil pressure alarm (section 3) | Oil alarm panel, Error theme (W) | Same |
| 2 | Oil temperature alarm (section 3) | Oil alarm panel, Error theme (W) | Same |
| 3 | Any error entry | Error panel, Error theme | Same |
| 4 | Key present, key not present | Key panel (v2) | Ignored (Q-24, agreed) (W) |
| 5 | Lock | Lock panel (v2) | Ignored (Q-24, agreed) |
| style | Lights | Night on, Day off | Same |
| base | User screen | The current enabled screen | Same |

- The order of the oil alarms against errors, key and lock is Q-37.
- "User panel" in v2 becomes "user screen": the enabled screen that is current. Config exit and restoration return to it, as v2 returns to the user panel.
- In the Dash mount the key and lock lines are not acted on at all: no override, no `[T] Override` line, no restoration step for them. They are still sampled.
- Key not present and Lock only show while the device has power. Powered from the ignition, they cannot show with the ignition off. This is an accepted limit (Q-41).

## 3. Oil alarms

Agreed (Q-36): an oil pressure alarm and an oil temperature alarm, active in both mounts, with thresholds the user sets. The details are recommendations (Q-37 to Q-40).

1. **Pressure low.** Fires when the pressure has been at or below `Alarm Below` for 1 s, but only once the engine has run since power-on (section 8). So the alarm does not show with the ignition on and the engine off before the first start. A stall or a loss of oil pressure while driving fires it (Q-38). Logs `[T] Oil alarm: pressure low` (W).
2. **Temperature high.** Fires when the temperature has been at or above `Alarm Above` for 2 s, at any time. Logs `[T] Oil alarm: temperature high` (W).
3. **Clearing.** An alarm clears by itself once its value has recovered past the threshold plus a margin: pressure above `Alarm Below` + 0.2 bar, temperature below `Alarm Above` - 5 °C, each for 2 s. Logs `[T] Oil alarm: cleared` and restores the panel below it (Q-39) (W).
4. **Acknowledge.** A short or long press on the alarm panel acknowledges the alarms shown. They hide, the panel below shows again, and `[T] Oil alarm: acknowledged` is logged. An acknowledged alarm fires again only after its value has recovered (item 3) and crossed the threshold again. The screens still show the value in the danger colour (Q-39) (W).
5. **No reading.** Without a valid reading (sensor not ready, or implausible) an alarm cannot fire, and a fired alarm stays as it is. The sensor warning goes to the error panel as in v2.
6. **The alarm panel** shows the alarming value(s) in large digits, in the selected unit, with `LOW` or `HIGH` ([screens.md](screens.md#oil-alarm-panel)). If both alarms are active, it shows both, pressure first.
7. **Danger colouring.** The gauge danger zones and the danger colour of every value use the same thresholds as the alarms, so "danger" means one thing everywhere (Q-40).
8. **Interrupts.** An oil alarm interrupts Config (closing it, as a v2 override does), the error panel, the key and lock panels and every screen. It waits for the splash to finish, as v2 overrides do (Q-06).

## 4. Screens

1. Each mount has a fixed list of screens it may show, in a fixed order ([screens.md](screens.md#catalogue)). Each screen is enabled or disabled by a toggle in Config, Screens (Q-25). What is enabled is the user's choice.
2. Cluster: Oil is home and always enabled; it has no toggle. The extra screens (Readout, Pressure, Temperature, Warm-up, Session, and the timing screens from phase 6) are off by default. With none enabled, the Cluster mount behaves as v2 plus the oil alarms (W: the 9 v2 parts pass unchanged).
3. Dash: every screen has a toggle. Default enabled: Oil, Readout, Warm-up, Session. Turning off the last enabled screen is refused: the toggle stays on and `[T] Screens: last screen kept` is logged.
4. Each mount keeps its own set of toggles. Switching the mount and back restores them.
5. Disabling the screen that is shown does not change the screen while Config is open; Config exit then goes to home (Cluster: Oil; Dash: the first enabled screen).
6. The device never changes the screen by itself. Only a short press, an override and its restoration change it (Q-26, agreed: no return timer).

## 5. Start screen

- Cluster: as v2. The Default Panel setting (Oil or Config) chooses the first panel, behind the splash if on. Key and lock at boot still show their panel at once.
- Dash: the first enabled screen in screen order, behind the splash if on (Q-27). Default Panel is not shown in the Dash menu and not used. Key and lock at boot are ignored.

## 6. Buttons

| Where | Short press | Long press |
|---|---|---|
| Any screen, either mount | Next enabled screen, wrapping; logs `[T] Screen: next` and then `Panel loaded: <name>` (W) | Open Config |
| A screen when it is the only one enabled (Cluster with no extras, or Dash with one screen) | Nothing (as v2's Oil panel) | Open Config |
| Oil alarm panel | Acknowledge (section 3) | Acknowledge |
| Mount confirmation | Next row | Choose the row (section 1a) |
| Splash, Key, Lock, Error, Config | As v2 | As v2 |

No screen has its own button action until the timing screens (section 11). The button grammar for those is Q-28, which must be decided in v2.1.

## 7. Power

- The device is powered from the ignition. With the ignition off it is off, so Key not present and Lock do not show then. Accepted for v2.1 (non-goal in [README.md](README.md#non-goals-for-v21)).
- Powering the device from the key and lock signals, and whether it boots fast enough to show just the override, is investigated in Q-41. The boot already skips the splash when key or lock is active at power-on (v2). The time from power-on to the first panel is measured on the bench (V-26) before Q-41 is decided.

## 8. Engine running and sessions

1. The engine counts as running once oil pressure has been at least 0.3 bar for 2 s, and as stopped once it has been below 0.2 bar for 5 s (Q-29). Logs `[T] Engine: running` and `[T] Engine: stopped`. The pressure alarm (section 3) uses "has run since power-on" to arm.
2. While no valid pressure reading exists, the engine cannot start running; a running engine stays running while the reading is invalid.
3. A session starts when the engine starts running and ends when it stops. When a session resets (a new start, a short stop, a power cycle) is decided after the core of v2.1 is complete (Q-30, deferred). Until then: a new start resets the session.
4. Per session: run time; minimum and maximum pressure and temperature, collected from 10 s after the start.
5. Warm-up: the time from session start until the oil temperature first reaches the `Warm At` setting (60, 70, 80 or 90 °C, default 80 °C, under Oil Temp.; Q-31). Logs `[T] Warm-up: reached` once per session.
6. Nothing is saved to NVS; a power cycle starts with no session.
7. Sessions are tracked in both mounts, whichever panel is shown (as the sensors are sampled on every panel, Q-21).

## 9. Units

Every numeric value on a screen, on the oil alarm panel and in the alarm threshold options is shown in the Pressure Unit (bar with one decimal, PSI, kPa) and Temperature Unit (C, F) settings (Q-33). Gauge scales stay in bar and °C. The `[T] Pressure reading` and `[T] Temperature reading` lines stay in bar and °C.

## 10. Config

Changes to the menu in [../config.md](../config.md):

| Section | Field | Options | Default | Mounts | Effect |
|---|---|---|---|---|---|
| System | Mount | Cluster, Dash | Cluster | both | Confirmation, then saved and restart (section 1) |
| System | Default Panel | Oil, Config | Oil | Cluster only | As v2 |
| Screens (new) | Oil | on, off (toggle) | on | Dash only | Screen order |
| Screens | Readout, Pressure, Temperature, Warm-up, Session | on, off (toggle) | Cluster off; Dash Readout, Warm-up, Session on | both | Screen order |
| Screens | Timing screens (phase 6, Q-42) | on, off (toggle) | off | both | Screen order |
| Oil Press. | Alarm Below | 0.3, 0.5, 0.8, 1.0, 1.5 bar | 0.5 bar | both | Section 3 (Q-40) |
| Oil Temp. | Alarm Above | 90, 100, 110, 120 °C | 100 °C | both | Section 3 (Q-40) |
| Oil Temp. | Warm At | 60, 70, 80, 90 (°C) | 80 | both | Section 8 |
| Display | Night Brightness | 0% to 100% | 100% | both | Optional, Q-35 |

- Sections stay sorted by title: Button, Display, Oil Press., Oil Temp., Screens, Splash Scr., System, then About and Exit.
- A row that does not apply to the running mount is not shown. A section with no rows for the mount is not shown (none today).
- About gains a row `Mount: Cluster` or `Mount: Dash`, the mount in use.
- Every other rule of the v2 menu holds: saved and applied at once (except Mount, which confirms and restarts), Back rules (Q-09), row 0 highlighted.

## 11. Timing screens

Required in v2.1, as the last phase of screens (phase 6 in [plan.md](plan.md)), so later value can be built on them. At least a stopwatch and a lap timer, in both mounts. What they do and how the button drives them is decided in Q-28 and Q-42 before phase 6 starts; this section is filled in then.

## 12. Install guide

Required in v2.1: `docs/install.md`, covering both mounts. It must cover:

1. Parts: the board, the display, the Bosch 0 261 230 482 sender and its mating connector, the 12 V input conditioning ([../hardware.md](../hardware.md#12-v-input-conditioning)), the button.
2. Sender: where it is fitted in the oil system, thread and adapter, sealing.
3. Power: the ignition feed, fuse, regulator, ground point.
4. Cluster mount: removing the stock oil pressure gauge, fitting the display in its place, tapping the key present, key not present, lock and lights signals, where the button goes.
5. Dash mount: the pod, where it sits, routing the wiring from the engine bay and the fuse box, the lights signal (key and lock not needed), where the button goes.
6. First power-on: choosing the mount (with the confirmation), setting the alarm thresholds and units, checking the readings against a reference gauge.
7. Checks before driving: the alarm fires (sender unplugged gives a sensor warning; a known low or high value gives the alarm), the theme follows the lights.

## 13. Unchanged

Errors and the error panel (except their priority, section 2), themes and their colours, sensing and the sensor warnings, the splash, the boot guard and fault screens, the button timing, the build envs.

## 14. New `[T]` lines

| Line | When |
|---|---|
| `Mount: %s` (`Cluster`, `Dash`) | Every boot, after settings load and before the first panel |
| `Mount change: restarting` | A confirmed mount change was saved; the restart follows |
| `Mount change: cancelled` | Cancel chosen in the mount confirmation |
| `Screen: next` | A short press moves to the next screen |
| `Screens: last screen kept` | A toggle that would leave the Dash screens empty was refused |
| `Oil alarm: pressure low` | The pressure alarm fired |
| `Oil alarm: temperature high` | The temperature alarm fired |
| `Oil alarm: cleared` | An alarm cleared by itself |
| `Oil alarm: acknowledged` | A press acknowledged the alarms shown |
| `Engine: running`, `Engine: stopped` | Engine state change (section 8) |
| `Warm-up: reached` | Oil reached Warm At in this session |

Each goes into `include/utilities/test_events.h`; a scenario that waits for one is changed in the same commit as the string (CLAUDE.md).
