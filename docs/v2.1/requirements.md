# v2.1 behavioural specification

What v2.1 adds or changes, as changes to the v2 specification in [../requirements.md](../requirements.md). Anything not mentioned here behaves as in v2. Every product decision is agreed ([decisions.md](decisions.md)) except Q-30 (sessions), which is deferred; its provisional rules are given.

The parts marked (W) get a Wokwi check ([plan.md](plan.md#testing)).

## 1. Mount

1. The mount is a setting: `Cluster` (default) or `Dash` (Q-22). It is under Config, System. A device is installed in one place only.
2. The mount is read once at boot, after the settings load, and stays fixed until the next boot. Boot logs `[T] Mount: Cluster` or `[T] Mount: Dash` (W).
3. Choosing the other mount in Config does not save it straight away. It opens a confirmation (section 1a). Choosing the mount already in use changes nothing.
4. On confirm, the device saves the mount. If the save succeeded it logs `[T] Mount change: restarting` and restarts at once; it boots in the new mount, with the splash if Show Splash is on (Q-23) (W). If the save failed, the device does not restart and the mount in use does not change: the in-memory mount setting goes back to the mount in use, so a later save of another setting does not store the new mount. The "Saving settings failed" warning shows at once and deactivates the Config screen (Q-53).
5. A software restart for a mount change queues no reset warning and does not count towards the crash-loop guard (v2: a software restart is not an unexpected reset).
6. A device with no stored mount (every device updated from v2) runs as Cluster.

### 1a. Mount confirmation

The confirmation is a Config menu view, drawn so it cannot be mistaken for an ordinary option list (W):

- Title `Change mount?`, in the warning colour (the `WARN` colour of the error panel).
- A highlighted block, with a warning-colour border and text, that says what changes:

| Change | Block text |
|---|---|
| Cluster to Dash | `DASH: key and lock warnings off. Screens: your Dash set.` |
| Dash to Cluster | `CLUSTER: key and lock warnings on. Oil screen always first.` |

- Two rows: `Cancel` and `Restart as Dash` (or `Restart as Cluster`). `Cancel` is row 0 and highlighted when the view opens, so a careless long press cancels.
- Short press moves between the two rows. Long press on `Cancel` returns to the System section, saves nothing and logs `[T] Mount change: cancelled`. Long press on `Restart as ...` continues with section 1 item 4.
- Any notification during the confirmation deactivates the Config screen (section 2.3, Q-53) and cancels the press in progress (section 2.5). Nothing is saved.

## 2. Screens and the button

### 2.1 Screen order

1. Each mount has a fixed list of screens it may show, in a fixed order ([screens.md](screens.md#catalogue)). The **screen order** of a mount is its enabled screens in that order, followed by Config (Q-25, Q-43).
2. Config is always the last screen and always enabled, in both mounts. It has no toggle.
3. Cluster: Oil is always first and always enabled; it has no toggle. The extra screens (Readout, Pressure, Temperature, Warm-up, Session, Stopwatch, Lap Timer) are toggles, off by default. Default screen order: Oil, Config.
4. Dash: every screen except Config is a toggle. Default enabled: Oil, Readout, Warm-up, Session. With none enabled the screen order is Config alone, and that is allowed.
5. Each mount keeps its own set of toggles. Switching the mount and back restores them.
6. Toggles are changed in the Config menu, so the screen shown while they change is always Config. The next short press after leaving the menu goes to the first screen of the new order.
7. The device never changes the screen by itself. Only a short press changes it; a notification covers it while it shows (section 3) (Q-26: no return timer).

### 2.2 Start screen

- Both mounts start on the first screen of the screen order (Q-27), in view mode, behind the splash if Show Splash is on: Oil in the Cluster mount; the first enabled screen in the Dash mount, or Config if nothing else is enabled (W).
- The v2 Default Panel setting is removed (Q-43). A v2 device that had Default Panel set to Config starts on Oil.
- Cluster: key or lock active at boot shows its panel at once, with no splash, as v2. Dash: key and lock at boot are ignored.

### 2.3 View and active mode

1. Every screen is in **view mode** when it is shown (Q-44).
2. A screen either has actions (Config, Stopwatch, Lap Timer) or has none (Oil, Readout, Pressure, Temperature, Warm-up, Session).
3. A long press on a screen with actions makes it **active**: `[T] Screen: active`. While it is active, its presses belong to it (section 2.4).
4. A long press on a screen with no actions changes nothing but flashes the mode ring grey for about 0.5 s: `[T] Screen: no actions` (W).
5. A screen leaves active mode by its own deactivation (long press on a timer; the Exit row or Back from the main menu on Config), or because a notification shows. Either way it logs `[T] Screen: view`.
6. Any notification (section 3), errors included, that shows over an active screen deactivates it (Q-53): when no notification is left, the screen returns in view mode. A running timer is stopped at the moment the notification showed. An open Config menu is closed; nothing is lost because Config saves every choice at once. No screen, active or not, holds a notification back.
7. **Mode ring**, at the edge of the round display ([screens.md](screens.md#mode-ring)): none in view mode; solid in the theme's accent colour while active; a grey flash for "no actions".

### 2.4 Buttons

| Where | Short press | Long press |
|---|---|---|
| Any screen, view mode | Next screen in the screen order, wrapping; logs `[T] Screen: next`, then `Panel loaded: <name>`. Nothing if it is the only screen (W) | Has actions: activate (`[T] Screen: active`). No actions: grey ring flash (`[T] Screen: no actions`) (W) |
| Config screen, active (the menu) | Next row, as v2 | Select, as v2. The Exit row and Back from the main menu deactivate: the Config screen shows in view mode, `[T] Screen: view` (W) |
| Stopwatch, active | Start, or stop (time accumulates) | Stop, deactivate (`[T] Screen: view`) |
| Lap Timer, active | First press: start lap 1. Then: end the lap, start the next | Stop, deactivate (`[T] Screen: view`) |
| Any notification (oil alarm, error, key, lock) | Dismiss the one shown; the next notification shows, or the current screen (section 3) | Dismiss all notifications (`[T] Notifications: dismissed all`) |
| Splash | Skip to the start screen (v2, Q-08) | Ignored (v2: opened Config) |
| Mount confirmation | Next row | Choose the row (section 1a) |

For the error panel this is the v2 behaviour (short: the viewed error goes, the next shows; long: clear all), now extended to every notification.

The `ButtonFsm` timing is unchanged: short on release, long once while held. It gains a cancel (section 2.5) and reports when the completed press started (for the timers, section 5).

### 2.5 A press acts only on what was shown when it started

1. When what is shown changes in a way the press in progress did not cause, that press is cancelled (Q-52, Q-58): no short press on its release, no long press while it is still held. Logs `[T] Button: cancelled` (W). Such changes are:
   - a notification shows, over a screen or in place of another notification;
   - the notification shown is replaced: another source, another error entry (for example the shown one expired), or a key state change on the Key panel;
   - the notification shown leaves by itself (its condition cleared, or an error expired) and the screen or the next notification shows;
   - the splash ends by itself.
2. Changes the press caused do not cancel anything: what shows after a dismiss, the next screen after a short press, a mode change.
3. A press that completes in the same loop pass as such a change is dropped too. The `[T] Button: short` or `Button: long` line for it is still logged, followed by `Button: cancelled`.
4. The user releases the button and presses again on what is now shown to act on it.
5. Whatever the cancelled press was for is not done: a lap is not marked, a timer is not started or stopped by it, a Config row is not chosen, a notification is not dismissed, a screen is not activated.
6. A long press that fired before the change has already acted.

## 3. Notifications

What the system puts on the display, over the screens (Q-46). v2's overrides and error panel, and v2.1's oil alarms, are all notifications.

### 3.1 Sources and priority

| Priority | Notification | Lifetime | Panel and theme | Cluster | Dash |
|---|---|---|---|---|---|
| 1 | Oil pressure low (section 4) | Held | Oil alarm panel, Error theme (W) | yes | yes |
| 2 | Oil temperature high (section 4) | Held | Oil alarm panel, Error theme (W) | yes | yes |
| 3 | Each error log entry, most severe first, then oldest | Latched | Error panel (v2), Error theme | yes | yes |
| 4 | Key present, key not present | Held | Key panel (v2), lights theme | yes | no (Q-24) (W) |
| 5 | Lock | Held | Lock panel (v2), lights theme | yes | no (Q-24) |

- **Held**: exists while its condition holds (its line is active, or its alarm has fired and not cleared). **Latched**: exists until dismissed.
- The mount profile switches sources on or off. In the Dash mount the key and lock lines are not acted on at all: no notification, no `[T] Override` line. They are still sampled.
- The two oil alarms are separate notifications: with both active, pressure shows first, temperature after it is dismissed.
- Key not present and Lock only show while the device has power. Powered from the ignition, they cannot show with the ignition off (Q-41: accepted for v2.1).
- **Line hold (Q-50).** The key present, key not present and lock lines count as on from their first debounced edge until they have been off for 2 s. A blinking lamp therefore reads as steady on. `[T] Override cleared: ...` comes 2 s after the line drops (v2: at once). The lights line has no hold.

### 3.2 What shows

1. Every pass, the display shows the highest-priority notification that is active and not dismissed. With none, it shows the current screen (in view mode, section 2.3). There is no separate restoration step: when a notification goes, whatever is next by this rule shows (`[T] Restore: ...` as v2).
2. The theme is the shown notification's theme; with no notification, the lights theme (Day or Night).
3. Notifications wait for the splash to finish (Q-06).
4. Every notification that shows over an active screen deactivates it (section 2.3, Q-53). Any change of what is shown that a press did not cause cancels the press in progress (section 2.5, Q-52, Q-58).
5. Only the splash holds notifications back (item 3); no screen does (Q-53).
6. Only the error panel shows a count (`errors: N`, as v2).

### 3.2a Error expiry

An error entry expires by level, counted from when it first shows on the error panel, not from when it is reported (Q-56): warning 3 s, error 5 s, critical never. An entry on screen expires too; the next one shows, or the current screen. An entry that has not shown yet (behind an oil alarm or the splash) does not expire. When the log is full the v2 drop rule applies (lowest severity, then oldest).

### 3.3 Dismissing

1. **Short press** dismisses the notification shown; the next one shows, or the current screen (W).
   - A held notification stays dismissed until its condition clears and comes back. For Key, a change of key state (present to not present, or back) also brings it back. No timeout.
   - A latched notification (an error entry) leaves the error log, a critical error included (Q-57; v2 kept it listed, Q-12).
2. **Long press** dismisses every notification: held ones are dismissed (they re-arm as above), the error log is cleared. Logs `[T] Notifications: dismissed all` (W).
3. A notification that becomes active while another is dismissed still shows.
4. Log lines per kind, as before: Key and Lock `[T] Override dismissed: Key` or `Lock`; oil alarm `[T] Oil alarm: acknowledged`; errors the v2 `ErrorPanel: ...` lines. A long press logs `[T] Notifications: dismissed all` whatever is shown; over an oil alarm it logs no `Oil alarm: acknowledged` line, and over the error panel the v2 `ErrorPanel: long press, clearing all` comes first.
5. Lights and the theme are not affected by dismissing.
6. Every notification panel shows the same hint for the same presses: error panel `short: next, long: all` (v2: `long: exit`), oil alarm panel `short: ok, long: all`, Key and Lock panels `short: hide, long: all` (new).

## 4. Oil alarms

An oil pressure alarm and an oil temperature alarm, active in both mounts, with thresholds the user sets (Q-36 to Q-40).

1. **Pressure low.** Fires when the pressure has been at or below `Alarm Below` for 1 s, but only once the engine has run since power-on (section 6). So the alarm does not show with the ignition on and the engine off before the first start. A stall or a loss of oil pressure while driving fires it (Q-38). Logs `[T] Oil alarm: pressure low` (W).
   - **Caveat (Q-54, accepted):** an engine that never reaches 0.3 bar for 2 s after power-on (no oil, a failed pump, a sender wired wrong) never arms the pressure alarm. The gauges and numbers still show the low value in the danger colour. The install guide says to confirm the pressure rises after every start (section 11).
2. **Temperature high.** Fires when the temperature has been at or above `Alarm Above` for 2 s, at any time. Logs `[T] Oil alarm: temperature high` (W).
3. **Clearing.** An alarm clears by itself once its value has recovered past the threshold plus a margin: pressure above `Alarm Below` + 0.2 bar, temperature below `Alarm Above` - 5 °C, each for 2 s. Logs `[T] Oil alarm: cleared` and restores the panel below it (Q-39) (W).
4. **Acknowledge.** The alarms are held notifications (section 3). A short press on the alarm panel dismisses (acknowledges) the alarm shown, logs `[T] Oil alarm: acknowledged`, and the next notification or the current screen shows; a long press dismisses all notifications. An acknowledged alarm fires again only after its value has recovered (item 3) and crossed the threshold again. The screens still show the value in the danger colour (Q-39, Q-46) (W).
5. **No reading.** Without a valid reading (sensor not ready, or implausible) an alarm cannot fire, and a fired alarm stays as it is. The sensor warning goes to the error panel as in v2.
6. **The alarm panel** shows the alarming value in large digits, in the selected unit, with `LOW` or `HIGH` ([screens.md](screens.md#oil-alarm-panel)); `--` while the reading is implausible (Q-48). One alarm per panel; with both active, pressure shows first.
7. **Danger colouring.** The gauge danger zones and the danger colour of every value use the same thresholds as the alarms, so "danger" means one thing everywhere (Q-40).
8. **Priority.** The oil alarms are the top two notifications, above errors, key and lock (Q-37): an alarm covers the error panel and the key and lock panels as well as every screen. It waits for the splash to finish (Q-06).
9. **Output.** The display only. No buzzer or warning-light output (Q-40). While an alarm shows, the backlight is at least 50 %, whatever Brightness or Night Brightness is set to (Q-51).
10. **No Off option.** The alarms cannot be switched off (Q-40).

## 5. Timing screens

Stopwatch and Lap Timer, in both mounts, off by default (Q-42).

1. **Activate** (long press in view mode): the timer resets to zero and waits; `[T] Timer: reset`. Nothing runs until the first short press.
2. **Stopwatch, active.** Short press starts (`[T] Timer: start`) or stops (`[T] Timer: stop`); a start after a stop continues from the stopped time (W).
3. **Lap Timer, active.** The first short press starts lap 1 (`[T] Timer: start`). Each further short press ends the current lap and starts the next (`[T] Timer: lap`). Shown: current lap time, last lap, best lap, lap number.
4. **Deactivate** (long press while active): all timing stops (`[T] Timer: stop` if it was running), then `[T] Screen: view`. The final values stay shown in view mode until the next activation.
5. A lap in progress when the Lap Timer stops is shown but not counted: it is not the last lap and not a candidate for the best lap.
6. **Notifications.** Any notification, errors included, showing over an active timer stops it at that moment (`[T] Timer: stop` if it was running) and the screen returns in view mode (section 2.3, Q-53) (W). A press in progress is cancelled and not timed (section 2.5).
7. A timer runs only while its screen is active. Leaving the screen needs a deactivation first, which stops it.
8. Timers are independent of engine sessions (section 6). RAM only; a power cycle starts empty.
9. Every timer event (start, stop, lap, and the stop on a deactivating long press) is timed at the moment the button went down for that press, not when the press is recognised (Q-55). The hold time therefore does not enter lap times, and a long press that stops the stopwatch does not add the long-press time.

## 6. Engine running and sessions

1. The engine counts as running once oil pressure has been at least 0.3 bar for 2 s, and as stopped once it has been below 0.2 bar for 5 s (Q-29). Logs `[T] Engine: running` and `[T] Engine: stopped`. The pressure alarm (section 4) uses "has run since power-on" to arm.
2. While no valid pressure reading exists, the engine cannot start running; a running engine stays running while the reading is invalid.
3. A session starts when the engine starts running and ends when it stops. When a session resets (a new start, a short stop, a power cycle) is decided after the core of v2.1 is complete (Q-30, deferred). Until then: a new start resets the session.
4. Per session: run time; minimum and maximum pressure and temperature, collected from 10 s after the start, from valid readings only (Q-48).
5. Warm-up: the time from session start until the oil temperature first reaches the `Warm At` setting (60, 70, 80 or 90 °C, default 80 °C, under Oil Temp.; Q-31). Logs `[T] Warm-up: reached` once per session.
6. Nothing is saved to NVS; a power cycle starts with no session.
7. Sessions are tracked in both mounts, whichever panel is shown (as the sensors are sampled on every panel, Q-21).

## 7. Units

Every numeric value on a screen, on the oil alarm panel, in the alarm threshold options and in the Warm At options is shown in the Pressure Unit (bar with one decimal, PSI, kPa) and Temperature Unit (C, F) settings (Q-33). Gauge scales stay in bar and °C. Thresholds are stored in bar and °C. The `[T] Pressure reading` and `[T] Temperature reading` lines stay in bar and °C. Q-03 is superseded.

Values are converted and rounded to the shown precision (bar to one decimal; PSI, kPa, °C and °F to whole numbers). The option lists, as shown:

| Setting | Stored | bar | PSI | kPa | C | F |
|---|---|---|---|---|---|---|
| Alarm Below | 0.3, 0.5, 0.8, 1.0, 1.5 bar | 0.3, 0.5, 0.8, 1.0, 1.5 | 4, 7, 12, 15, 22 | 30, 50, 80, 100, 150 | | |
| Alarm Above | 90, 100, 110, 120 °C | | | | 90, 100, 110, 120 | 194, 212, 230, 248 |
| Warm At | 60, 70, 80, 90 °C | | | | 60, 70, 80, 90 | 140, 158, 176, 194 |

The danger colour and the alarms use the stored value, not the rounded label.

## 8. Config

Config is the last screen (section 2). In view mode it shows a card; long press opens the menu, which works as in v2. Changes to the menu in [../config.md](../config.md):

| Section | Field | Options | Default | Mounts | Effect |
|---|---|---|---|---|---|
| System | Mount | Cluster, Dash | Cluster | both | Confirmation, then saved and restart (section 1) |
| System | ~~Default Panel~~ | | | | Removed (Q-43) |
| Screens (new) | Oil | on, off (toggle) | on | Dash only | Screen order |
| Screens | Readout, Pressure, Temperature, Warm-up, Session | on, off (toggle) | Cluster off; Dash Readout, Warm-up, Session on | both | Screen order |
| Screens | Stopwatch, Lap Timer | on, off (toggle) | off | both | Screen order |
| Oil Press. | Alarm Below | 0.3, 0.5, 0.8, 1.0, 1.5 bar | 0.5 bar | both | Section 4 (Q-40) |
| Oil Temp. | Alarm Above | 90, 100, 110, 120 °C | 100 °C | both | Section 4 (Q-40) |
| Oil Temp. | Warm At | 60, 70, 80, 90 (°C) | 80 | both | Section 6 |
| Display | Night Brightness | 0% to 100% | 100% | both | Backlight while the lights line is on (Q-35) |

- Sections stay sorted by title: Button, Display, Oil Press., Oil Temp., Screens, Splash Scr., System, then About and Exit.
- Config never appears in Screens.
- A row that does not apply to the running mount is not shown. A section with no rows for the mount is not shown (none today).
- About gains a row `Mount: Cluster` or `Mount: Dash`, the mount in use.
- Exit, and Back from the main menu, return to the Config screen in view mode (v2: to the user panel).
- Threshold options are shown in the selected unit (Q-33).
- Every other rule of the v2 menu holds: saved and applied at once (except Mount, which confirms and restarts), Back rules (Q-09), row 0 highlighted.
- The NVS key `cfg_system/default_panel` is no longer read. It is left in place.

## 9. Brightness at night

`Night Brightness` (Q-35) is the backlight level while the lights line is on; `Brightness` applies while it is off. Both mounts. Default 100 %, so a default device is unchanged. While an oil alarm shows, the backlight is at least 50 % (Q-51).

## 10. Power

- The device is powered from the ignition. With the ignition off it is off, so Key not present and Lock do not show then. Accepted for v2.1 (Q-41).
- Power from the key and lock signals is not part of v2.1.

## 11. Install guide

Required in v2.1: `docs/install.md`, covering both mounts. It must cover:

1. Parts: the board, the display, the Bosch 0 261 230 482 sender and its mating connector, the 12 V input conditioning ([../hardware.md](../hardware.md#12-v-input-conditioning)), the button.
2. Sender: where it is fitted in the oil system, thread and adapter, sealing.
3. Power: the ignition feed, fuse, regulator, ground point.
4. Cluster mount: removing the stock oil pressure gauge, fitting the display in its place, tapping the key present, key not present, lock and lights signals, where the button goes.
5. Dash mount: fitting the board, display and button into a pod and where the pod sits (the pod itself is not part of v2.1, Q-59), routing the wiring from the engine bay and the fuse box, the lights signal (key and lock not needed), where the button goes.
6. Using the button: short press moves on, long press activates (section 2); Config is the last screen.
7. First power-on: choosing the mount (with the confirmation), setting the alarm thresholds and units, checking the readings against a reference gauge.
8. Checks before driving: the alarm fires (sender unplugged gives a sensor warning; a known low or high value gives the alarm), the theme follows the lights.
9. The pressure alarm caveat (Q-54): the alarm arms only after the engine has built oil pressure once, so after every start, and above all after an oil change or engine work, confirm the pressure reading rises.

## 12. Unchanged

Error reporting and the error panel's look and count (its priority and presses follow section 3, expiry section 3.2a, its hint section 3.3; a critical error no longer stays listed once pressed, Q-57), the Key and Lock panels' look, themes and their colours, sensing and the sensor warnings, the splash (except that a long press no longer opens Config), the boot guard and fault screens, the button timing (`ButtonFsm` thresholds and debounce; it gains a cancel and the press start time, section 2.4), the build envs.

## 13. `[T]` lines

New:

| Line | When |
|---|---|
| `Mount: %s` (`Cluster`, `Dash`) | Every boot, after settings load and before the first panel |
| `Mount change: restarting` | A confirmed mount change was saved; the restart follows |
| `Mount change: cancelled` | Cancel chosen in the mount confirmation |
| `Screen: next` | A short press moves to the next screen |
| `Screen: active` | A long press activated a screen with actions (for Config: the menu opens) |
| `Screen: view` | An active screen was deactivated (its own long press or Exit, or a notification) |
| `Screen: no actions` | A long press on a screen with no actions |
| `Override dismissed: %s` (`Key`, `Lock`) | A short press dismissed the Key or Lock notification |
| `Notifications: dismissed all` | A long press on any notification |
| `Button: cancelled` | What is shown changed, not by the press, while a press was in progress or in the pass it completed (section 2.5) |
| `Oil alarm: pressure low` | The pressure alarm fired |
| `Oil alarm: temperature high` | The temperature alarm fired |
| `Oil alarm: cleared` | An alarm cleared by itself |
| `Oil alarm: acknowledged` | A short press dismissed the alarm shown |
| `Engine: running`, `Engine: stopped` | Engine state change (section 6) |
| `Warm-up: reached` | Oil reached Warm At in this session |
| `Timer: reset`, `Timer: start`, `Timer: stop`, `Timer: lap` | Timing screens (section 5) |

Changed flows (same strings, different order): opening Config is now `Screen: next` and `Panel loaded: ConfigPanel`, then `Button: long` and `Screen: active`; leaving it logs `Screen: view` and no panel load (v2: `Panel loaded: OemOilPanel`). Wokwi parts 3, 4, 5, 6, 7 and 9 change with this. A long press on the error panel now also dismisses Key and Lock, so part 2 step 11 ends on the screen instead of the Key panel.

Each new line goes into `include/utilities/test_events.h`; a scenario that waits for one is changed in the same commit as the string (CLAUDE.md).
