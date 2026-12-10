# v2.1 decisions

The scope of v2.1 and the decisions it needs, each with its options and the outcome. Agreed decisions also have a line in [../decisions.md](../decisions.md) with the date. Behaviour-changing work in [plan.md](plan.md) names the decision it waits for.

IDs continue from v2 (the last v2 decision is Q-21).

## Scope (agreed 2026-12-07, refined 2026-12-08 and 2026-12-10)

From the product reviews of 2026-12-07 and 2026-12-08:

| Topic | Agreed |
|---|---|
| Purpose | A personal project, built for its creator, not for sale. Value is what the creator wants it to do. |
| Installs | A device is installed in one place only: in the cluster, or outside it (on the dash most likely, but not limited to it). Never both, never two devices sharing a sender. |
| Cluster mount | Replicates the stock gauge position: the Oil screen is always first and always on. Extras (such as more oil screens) are the user's choice. |
| Dash mount | Does not replicate the cluster. Only new and extra screens, one of which is the oil pressure and temperature screen. |
| Screens | The user enables the screens they want; a short press moves between them. Config is a screen too, always the last one and always on (Q-43). The device does not change screens by itself; notifications cover them while they show. |
| Button | One model on every screen and in both mounts: short press moves on, long press switches a screen with actions between view and active mode (Q-44). |
| Oil alarms | An oil pressure and an oil temperature notification, in both mounts, with user-set thresholds (Q-36 to Q-40). Shown on the display only. |
| Notifications | Key, lock, the oil alarms and errors are one concept, notifications: system-raised, shown by priority over the screens, dismissed with the same presses (Q-46). |
| Key and lock | With the ignition off they cannot show: accepted. A short press dismisses them (Q-45, Q-46). Power from the key and lock signals is not in v2.1 (Q-41). |
| Install guide | Part of v2.1, a requirement, not a prerequisite ([requirements.md](requirements.md#11-install-guide)). |
| Timing screens | A stopwatch and a lap timer, part of v2.1 as its last screen phase (Q-42). |
| Sessions | When a session resets is decided after the core of v2.1 is complete (Q-30). |
| Night brightness | In scope (Q-35). |
| Dash pod | Not part of v2.1: the enclosure is made or bought outside this project; the install guide covers fitting the device into one (Q-59). |

## Summary

| ID | Question | Status | Decision | Blocks |
|---|---|---|---|---|
| Q-22 | How is the installation chosen? | **Agreed** 2026-12-07 | One runtime setting, the mount | everything |
| Q-23 | How does a mount change take effect? | **Agreed** 2026-12-07 | Confirmation view, then save and restart at once; no restart if the save failed | V-10, V-11 |
| Q-24 | What do the vehicle lines do in the Dash mount? | **Agreed** 2026-12-07 | Key and lock are ignored; lights still set the theme; errors as v2 | V-08 |
| Q-25 | How are screens chosen? | **Agreed** 2026-12-08 | Fixed order, an enable mask per mount; Oil always on and first in Cluster; Config always last | V-01, V-16 |
| Q-26 | Does the Cluster mount go back to Oil by itself? | **Agreed** 2026-12-07 | No. The oil alarms cover safety | — |
| Q-27 | Which screen does the device start on? | **Agreed** 2026-12-08 | The first screen in the screen order, in both mounts; Config if nothing else is enabled. Default Panel is removed (Q-43) | V-02 |
| Q-28 | What does the button do on a screen? | **Agreed** 2026-12-08 | Replaced by the view and active model (Q-44) | V-02 |
| Q-29 | How is "engine running" detected? | **Agreed** 2026-12-08 | From oil pressure: running at 0.3 bar or more for 2 s, stopped below 0.2 bar for 5 s | V-12 |
| Q-30 | What is a session and when does it reset? | Deferred until the core of v2.1 is done | Provisional: one engine run; min and max after a settle time; RAM only | V-18 |
| Q-31 | When is the oil "warm"? | **Agreed** 2026-12-08 | A setting: 60, 70, 80, 90 °C, default 80 | V-19 |
| Q-32 | Does the pod use the same display? | **Agreed** 2026-12-08 | Yes, 240 x 240 GC9A01; a larger display is a later project | V-20 onwards |
| Q-33 | Do the unit settings apply now? | **Agreed** 2026-12-08 | Yes, to every number shown and to the alarm options; gauges stay in bar and °C. Supersedes Q-03 | V-15, V-17 |
| Q-34 | Where do the large digits come from? | **Agreed** 2026-12-08, amended 2026-12-10 | A generated digits-only font, 56 px; a second size at 40 px for any text that does not fit at 56 px | V-20 |
| Q-35 | Separate brightness at night? | **Agreed** 2026-12-08 | Yes, a Night Brightness setting, in scope | V-27 |
| Q-36 | Oil pressure and temperature overrides? | **Agreed** 2026-12-07 | Yes, both mounts, thresholds set by the user | phase 3 |
| Q-37 | Where do the oil alarms sit in the display priority? | **Agreed** 2026-12-08 | Above errors, key and lock; pressure above temperature | V-15 |
| Q-38 | When may the pressure alarm fire? | **Agreed** 2026-12-08 | Only once the engine has run since power-on | V-13 |
| Q-39 | How does an oil alarm clear? | **Agreed** 2026-12-08 | By itself on recovery with a margin, or by any press (acknowledge) | V-13, V-15 |
| Q-40 | Alarm thresholds: options, defaults, link to the gauges | **Agreed** 2026-12-08 | Pressure 0.3 to 1.5 bar, default 0.5; temperature 90 to 120 °C, default 100; no Off; gauge danger zones follow them; display only | V-14 |
| Q-41 | Should the device get power from the key and lock signals? | **Agreed** 2026-12-08 | Not in v2.1: ignition power only | — |
| Q-42 | Which timing screens, and what do they do? | **Agreed** 2026-12-08 | A stopwatch and a lap timer, driven in active mode; deactivating or a notification stops them | V-23 to V-25 |
| Q-43 | Is Config a screen? | **Agreed** 2026-12-08 | Yes: always the last screen, always on, no toggle. Default Panel is removed | V-01 to V-04 |
| Q-44 | One button model for every screen? | **Agreed** 2026-12-08 | View and active mode, long press switches; an edge ring shows the mode; both mounts | V-02, V-05 |
| Q-45 | How are the Key and Lock panels left? | **Agreed** 2026-12-08 | A short press dismisses the override until its line changes (now a case of Q-46) | V-02 |
| Q-46 | Are overrides, oil alarms and errors one concept? | **Agreed** 2026-12-08 | Yes: notifications, a priority layer over the screens. Short press dismisses the one shown, long press dismisses all; held notifications re-arm on a condition change | V-01, V-02, V-15 |
| Q-47 | When does a warning expire? | Superseded by Q-56 (2026-12-09) | Was: 10 s after it first shows; a warning on screen stays until pressed | — |
| Q-48 | What does a screen show for an implausible sender? | **Agreed** 2026-12-08 | Numbers show `--`; gauge needles hold the last good value (v2) | V-17, V-20 |
| Q-49 | Which notifications deactivate an active screen? | Superseded by Q-53 (2026-12-09) | Was: oil alarms, key and lock; errors wait while a screen is active | — |
| Q-50 | Do the key and lock lines need a blink filter? | **Agreed** 2026-12-08 | Yes: a line counts as on until it has been off for 2 s | V-30 |
| Q-51 | Can an oil alarm be hidden by a low backlight? | **Agreed** 2026-12-08 (default, no objection) | No: while an oil alarm shows, the backlight is at least 50 % | V-15 |
| Q-52 | What happens to a press in progress when a notification shows? | **Agreed** 2026-12-09 | It is cancelled. The user presses again on the notification; what the press was for on the previous screen is not done | V-02, V-32 |
| Q-53 | Can a screen hold a notification back? | **Agreed** 2026-12-09 | No. Every notification, errors included, takes over any screen at once and deactivates an active one. Supersedes Q-49 | V-01, V-02 |
| Q-54 | What if the engine never builds oil pressure after power-on? | **Agreed** 2026-12-09 (caveat) | The pressure alarm never arms. Accepted and documented | V-13, V-26 |
| Q-55 | When is a timer press timed? | **Agreed** 2026-12-09 | When the button went down for that press, not when the press is recognised | V-23, V-24, V-32 |
| Q-56 | When does an error notification expire? | **Agreed** 2026-12-09 | By level, from when it first shows, also while on screen: warning 3 s, error 5 s, critical never. Supersedes Q-47 | V-01 |
| Q-57 | What does a press do to a critical error? | **Agreed** 2026-12-09 | Removes it, as for any other error. Drops Q-12's acknowledged state in v2.1 | V-01 |
| Q-58 | What happens to a press in progress when what is shown changes in another way? | **Agreed** 2026-12-10 | Any change of what is shown that the press did not cause cancels it: a notification showing, being replaced or leaving, and the splash ending. Extends Q-52 | V-02, V-32 |
| Q-59 | Is the Dash pod part of v2.1? | **Agreed** 2026-12-10 | No: a non-goal. The install guide covers fitting the device into a pod | V-26 |

## Q-22: how the installation is chosen (agreed)

The device must work in two places with different duties. In the cluster it must replicate the stock gauge, including the key and lock warnings. Outside it, it must not.

| Option | For | Against |
|---|---|---|
| A. A build flag per mount (two firmware images) | Smallest code in each image | Two images to release and flash. Doubles the `test-wokwi*` envs and the Wokwi CI minutes. The hardware is the same. |
| B. Screens only: the user enables or disables each screen, including key and lock | One mechanism | Key and lock are overrides driven by input lines, not screens the user visits, so they still need their own switches: the mount comes back as several toggles. Allows unsafe mixes: a cluster install with the Oil screen off has no oil gauge. Mixes an install-time fact with a daily preference. |
| C. **One runtime mount setting, plus screen toggles inside each mount** | One image. The mount fixes the duties (overrides, forced screens, which screens are allowed); the toggles only choose among safe screens. Each mechanism matches how often it changes. | Two concepts to explain instead of one |

**Agreed: C.** The mount is a `Settings` field stored in NVS, read once at boot (see Q-23). The rules that follow from it are a `constexpr` profile in `lib/core`. `Dash` names every install outside the cluster. Reconsider A only if the pod ends up on different hardware (Q-32).

## Q-23: applying a mount change (agreed, with a confirmation)

The mount changes which panels may be shown, which overrides act, and which Config rows exist. Changing all of that while the device runs means resetting the navigator in whatever state it is in (key override showing, Config open, error panel up).

| Option | For | Against |
|---|---|---|
| A. Live: reset the navigator and reload | No restart | A new path that only this setting uses, with states (an override on screen, the error panel up) that are hard to test |
| B. Next boot, like Default Panel in v2 | Simplest | The menu shows a mount that is not running. The device is normally powered from the ignition, so "next boot" may be the next drive |
| C. **Save, then restart at once** | Boot is the only code path that reads the mount. A software restart is not a crash for `BootGuard` (`ESP_RST_SW` is `ResetClass::Other`) and queues no warning. Costs one splash | A 2 s blank and splash |

**Agreed: C, behind a confirmation step** that highlights what changes, so the user understands what they are switching between. Details in [requirements.md](requirements.md#1a-mount-confirmation):

- Choosing the other mount opens a `Change mount?` view in the warning colour, with a highlighted block saying what changes (key and lock warnings on or off, whether Oil is forced) and two rows, `Cancel` (highlighted first) and `Restart as <mount>`.
- The confirmation is a `ConfigMenu` state, so it is host-tested with the rest of the menu.
- The restart happens only after the save succeeded. If the save failed (`NvsWriteFailed` or `NvsUnavailable`), a restart would come back in the old mount, so the device stays up and the usual "Saving settings failed" warning shows.
- After a failed save the in-memory mount setting goes back to the mount in use (agreed 2026-12-09). `SettingsStore::Save()` writes a failed field again on the next save, so without this a later save of any other setting would store the new mount, and the next boot would change mount with no confirmation.
- Log `[T] Mount change: cancelled` on Cancel, `[T] Mount change: restarting` before the restart, and `[T] Mount: Cluster` or `[T] Mount: Dash` at every boot.

## Q-24: vehicle lines in the Dash mount (agreed)

| Line | Cluster | Dash | Why |
|---|---|---|---|
| Key present, key not present | Override: key panel | Ignored | The cluster still shows the key warning in its stock place. |
| Lock | Override: lock panel | Ignored | Same |
| Lights | Day or Night theme | Day or Night theme | Night red matches the dash lighting wherever the device sits |
| Errors | Error panel | Error panel | The error panel is about this device and its sensors, not the car |
| Oil alarms | Oil alarm panel | Oil alarm panel | About the engine, wherever the device sits (Q-36) |

The lines may be unwired in a Dash install. They have pull-downs, so an unwired line reads inactive; ignoring them makes that irrelevant.

## Q-25: choosing screens (agreed)

| Option | For | Against |
|---|---|---|
| A. **Fixed order, one enable bit per screen, one mask per mount** | Simple to store (one int per mount), simple to show (a toggle per screen), predictable order | The user cannot reorder |
| B. A user-ordered list | Any order | Needs an ordering UI on a one-button device; more NVS |

**Agreed: A.**

- The screen order of a mount is: its enabled screens in the fixed order ([screens.md](screens.md#catalogue)), then Config (Q-43).
- Cluster: Oil is always first and always enabled; it has no toggle. The extra screens are off by default, so the default Cluster order is Oil, Config.
- Dash: every screen except Config is a toggle. Default enabled: Oil, Readout, Warm-up, Session. With none enabled the order is Config alone; that is allowed (the first proposal's "last screen kept" refusal is dropped).
- Each mount keeps its own mask, so switching mount and back restores the user's choice.
- `SCREEN_ORDER` is append-only, so the timing screens take the next bits. Config has no bit.
- No position indicator (page dots or a name label) when the screen changes: each screen's own title is enough.

## Q-26: return to Oil in the Cluster mount (agreed: no)

The first proposal had a timer that loaded the Oil screen after 30 s with no press.

**Agreed: no timer.** Which screens are enabled, and which one is shown, is the user's choice; they accept that a short press moves away from the Oil screen. The safety reason for the timer (a dangerous reading hidden behind another screen) is covered by the oil alarms (Q-36), which take over any screen. `ReturnTimer`, the `Return to Oil` setting and `[T] Screen: auto return` are dropped.

## Q-27: the start screen (agreed)

**Agreed:** both mounts start on the first screen in their screen order (Q-25), behind the splash when Show Splash is on: Oil in the Cluster mount, the first enabled screen in the Dash mount, or Config when the Dash mount has nothing else enabled. It starts in view mode. Not remembered across boots: storing the last screen on every press would wear the flash. The v2 Default Panel setting is removed (Q-43). In the Cluster mount, key or lock active at boot still shows its panel at once, as v2.

## Q-28: the button on a screen (agreed: replaced by Q-44)

The device has one button. v2 uses short press for nothing on the Oil panel and long press for Config everywhere except Config and Error. The timing screens need room for a screen's own actions.

| Option | For | Against |
|---|---|---|
| A. Short: next screen. Long: Config. On every screen | One rule everywhere; no `ButtonFsm` change | No room for a screen's own action (stopwatch start and stop, lap, reset) |
| B. Short: next screen. Long: the screen's own action, else Config | Allows one action | Config unreachable from a screen with an action; inconsistent |
| C. Add a double press | More gestures | A short press must wait for a possible second press (about 300 ms), so every short press feels slower. Changes `ButtonFsm` and its tests |
| D. Add a very long press for Config (2 x long-press time) | Frees long press for actions | Long press must then fire on release, not while held: changes the v2 rule and the Wokwi scenarios |
| E. A control mode on screens with actions, entered by long press, left by a long press or a timeout | Keeps A everywhere else, no `ButtonFsm` change | Config is unreachable from those screens; with only timing screens enabled, unreachable altogether |

**Agreed: none of these as such.** E was chosen first, then generalised in the review of 2026-12-08 into the model in Q-44, with Config made a screen (Q-43) so it is reached like any other screen.

## Q-29: engine running (agreed)

Several features need to know when the engine runs: the pressure alarm (Q-38) and the sessions. The board has no ignition or engine speed input, but oil pressure is a good proxy: it is near 0 bar with the engine off and well above it at idle.

**Agreed:** running starts when pressure is at least 0.3 bar for 2 s, and ends when it is below 0.2 bar for 5 s. No valid pressure reading (sensor not ready, or implausible) counts as "not running" for the start condition and freezes the state while running. Values are constants in `lib/core` (`ENGINE_RUN_*`), checked on the bench (V-29). Log `[T] Engine: running` and `[T] Engine: stopped`. Needed in phase 3 for the pressure alarm.

Note: a loss of oil pressure looks the same as the engine stopping. That is why the pressure alarm does not use "running" to decide whether it fires, only "has run since power-on" (Q-38).

## Q-30: sessions (deferred)

**Deferred** until the core of v2.1 is complete (after phase 6). The provisional rules, enough to build the Warm-up and Session screens:

- A session starts when the engine starts (Q-29) and ends when it stops.
- Run time counts from the start. Minimum and maximum pressure and temperature are collected while running, after a 10 s settle time (skips the start-up pressure spike and the cold-start minimum).
- A new start resets the session.
- Nothing is stored in NVS. A power cycle starts empty.

Questions for the later decision: does a short stop (a stall, a fuel stop) continue the session or start a new one; is a session per engine run, per drive or per track outing; should the last session survive a power cycle (the first NVS write that is not a user action); is there a manual reset (the Session screen could get an active mode under Q-44, with a long press in resetting it, as the timers do).

## Q-31: oil warm (agreed)

**Agreed:** a setting `Warm At` under Oil Temp., options 60, 70, 80 and 90 °C, default 80 °C. The Warm-up screen counts from the session start until the temperature reaches it. Log `[T] Warm-up: reached`.

## Q-32: pod hardware (agreed)

**Agreed:** v2.1 assumes the same board and the same 240 x 240 round GC9A01 (1.28 inch, about 32 mm across) outside the cluster. A larger round display (for example 2.1 inch, 480 x 480) means a new display driver, new draw buffer sizing (PSRAM) and every layout scaled: a separate project after v2.1. Keep all v2.1 layouts in one place per screen so they can be scaled later. The install guide covers the pod with the 1.28 inch display. Large digits (Q-34) are the readability measure for v2.1.

## Q-33: units (agreed)

Q-03 kept the unit settings with no visible effect, waiting for a numeric readout. v2.1 adds numeric readouts.

**Agreed:** numeric values on every screen, on the oil alarm panel and in the alarm threshold options honour Pressure Unit (bar, PSI, kPa) and Temperature Unit (C, F), through the conversions already in `core::units.h`. Gauge scales stay in bar and °C (they have no numbers on them). Thresholds are stored in bar and °C. Q-03 is superseded once this lands.

## Q-34: large digits (agreed)

The largest font enabled today is Montserrat 24. A readout readable at a glance needs digits of about 48 to 64 px.

| Option | Flash | Note |
|---|---|---|
| Enable `LV_FONT_MONTSERRAT_48` | ~60 to 80 KB (full ASCII) | Simplest |
| **Generate a digits-only font with `lv_font_conv`** (`0123456789.-:` plus the unit letters) | a few KB per size | One more generated asset under `src/fonts`, like the icons |

**Agreed:** the generated font, one size (56 px) for the main value. Until it exists (phase 6), the oil alarm panel and the plain Readout use Montserrat 24.

**Amended 2026-12-10:** at 56 px the long formats (`h:mm:ss` on the Session screen and on the timers from one hour, `mm:ss.t` on the Stopwatch) come out at about 190 to 235 px wide, depending on the font, against about 200 px of usable width at the centre line. V-20 measures every format at 56 px. Any text wider than 190 px uses a second size of the same generated font at 40 px (a few KB more). Short values (Readout, the oil alarm panel, Warm-up) stay at 56 px. The formats themselves do not change.

## Q-35: night brightness (agreed)

The pod sits in sunlight by day and in the driver's view at night, more so than the cluster.

**Agreed:** in scope. A `Night Brightness` setting (same options as Brightness, default 100 %) used while the lights line is on. Applies to both mounts. Phase 9.

## Q-36: oil alarms (agreed)

**Agreed:** in the same way that key, lock and lights override any screen, an oil pressure override and an oil temperature override, active in both mounts, with thresholds the user sets in Config. Details in Q-37 to Q-40.

## Q-37: priority of the oil alarms (agreed)

| Option | For | Against |
|---|---|---|
| A. **Oil pressure, oil temperature, errors, key, lock** | A live engine hazard is never hidden. The error panel can hold a warning about the device (a reset, a failed save) for a while (a critical one until a press, Q-56); it should not hide low oil pressure | A sensor warning and an alarm at once: the alarm hides the warning until it clears or is acknowledged |
| B. Errors, oil alarms, key, lock | Device faults first, as v2 | A queued warning (for example a reset warning from earlier) hides a live alarm until the user clears it |
| C. Errors, key, lock, oil alarms | Least change to v2 | Key not present or lock (Cluster) hides the alarm |

**Agreed: A.** Pressure above temperature: no pressure damages the engine within seconds, high temperature within minutes. An implausible sender cannot fire an alarm (requirements section 4 item 5), so the error panel still shows sender faults.

## Q-38: when the pressure alarm may fire (agreed)

Oil pressure is near 0 bar whenever the engine is off, so "pressure below the threshold" alone would show the alarm every time the ignition is on before the engine starts.

| Option | For | Against |
|---|---|---|
| A. Always, like the stock warning lamp | Simple, matches the car | Takes over the display at every ignition-on until the engine starts, and hides the key panel then |
| B. Only while the engine is running (Q-29) | No alarm with the engine off | A loss of oil pressure looks like the engine stopping: the alarm would clear itself 5 s after the failure it is there to show |
| C. **Only once the engine has run since power-on; then whenever pressure is low** | No alarm before the first start. A stall or a loss of pressure while driving fires it and it stays | After a normal stop with the ignition still on, the alarm shows until acknowledged or the ignition goes off. With ignition power, key off and engine stop happen together, so this is rare |

**Agreed: C**, with a 1 s confirmation time so a single noisy sample does not fire it. After an acknowledged alarm, it fires again only once the pressure has recovered and dropped again (Q-39), so a stalled engine does not re-fire it every second.

Caveat (Q-54): an engine that never reaches 0.3 bar for 2 s after power-on never arms the alarm.

## Q-39: clearing an oil alarm (agreed)

**Agreed:**

- **By itself**, when the value has recovered past a margin for 2 s: pressure above threshold + 0.2 bar, temperature below threshold - 5 °C. The margin stops a value sitting at the threshold from flickering the alarm. Logs `[T] Oil alarm: cleared`; the panel below returns (as v2 restoration).
- **By a press**, short or long: the alarms shown are acknowledged and hide. Logs `[T] Oil alarm: acknowledged`. An acknowledged alarm fires again only after its value has recovered and crossed the threshold again. The value stays in the danger colour on the screens, so the user still sees it.
- Long press does not open anything from the alarm panel: any press acknowledges. This avoids acting on a screen by accident while reacting to an alarm.

Refined by Q-46: the oil alarms are held notifications. A short press dismisses (acknowledges) the alarm shown; a long press dismisses every notification, queued errors included. The re-fire rule above is the general re-arm rule of held notifications.

## Q-40: alarm thresholds (agreed)

| Setting | Section | Options | Default | Why the default |
|---|---|---|---|---|
| `Alarm Below` | Oil Press. | 0.3, 0.5, 0.8, 1.0, 1.5 bar | 0.5 bar | The v2 danger zone |
| `Alarm Above` | Oil Temp. | 90, 100, 110, 120 °C | 100 °C | The v2 danger zone; 120 °C is the top of the gauge |

**Agreed:**

- No `Off` option: the alarms are the safety feature that lets screens be the user's choice (Q-26).
- The gauge danger zones and the danger colour of every value follow the thresholds, so one setting defines "danger". The defaults keep the v2 gauges unchanged.
- Options shown in the selected unit (Q-33), stored in bar and °C.
- The alarm is shown on the display only. No buzzer or warning-light output (a spare GPIO could drive one later; that is a hardware change outside v2.1).
- Check on the bench whether 100 °C is normal for this engine under load; if so, raise the default.

## Q-41: power from the key and lock signals (agreed: not in v2.1)

With the ignition off the device is off, so Key not present and Lock cannot show. This is accepted (scope).

| Option | For | Against |
|---|---|---|
| A. **Ignition power only** | No extra hardware. No drain with the car parked | Key not present and Lock never show with the ignition off |
| B. Power from the ignition, key and lock lines, joined by diodes | The device wakes when the cluster shows a key or lock warning | The lock light on many cars blinks, which would power-cycle the device at every blink. The device draws about 120 mA while any line is on (not measured): an immobiliser light that stays on drains the battery |
| C. B plus a self-hold: a free GPIO (for example 13, 14, 19 or 21) drives a MOSFET that keeps the power on for N seconds after the last line drops | Survives a blinking line; the firmware decides when to let go | More hardware; a firmware path that only matters with the ignition off |

**Agreed: A for v2.1.** B and C are a later project; the boot time from power-on to the first panel (estimated 0.5 to 1 s, not measured) and whether the car's lock light blinks would be measured then.

## Q-42: timing screens (agreed)

**Agreed:** two timing screens, Stopwatch and Lap Timer, in both mounts, driven by the view and active model (Q-44). Layouts in [screens.md](screens.md#7-stopwatch).

- **Activate** (long press in view mode): the timer resets to zero and waits. Nothing runs until the first short press, so the long press itself is not timed.
- **Stopwatch, active:** short press starts, short press stops, short press starts again (time accumulates). Shows `mm:ss.t`.
- **Lap Timer, active:** the first short press starts lap 1; each further short press ends the current lap and starts the next. Shows the current lap time, the last lap, the best lap and the lap number.
- **Deactivate** (long press while active): stops all timing. The final values stay shown in view mode until the next activation resets them. A lap in progress when the lap timer stops is shown but not counted as a lap and not used for the best lap.
- **Notifications:** a notification taking over an active timer stops it at that moment, as a deactivation; the screen returns in view mode (Q-44, Q-53).
- Timers do not run in the background: a timer only runs while its screen is active.
- Not linked to engine sessions (Q-30): timers start and stop only by button.
- RAM only; a power cycle starts empty. Lap history is current, last and best only (no list).
- ~~A lap is marked when the short press is recognised, which is on release (`ButtonFsm`): every lap carries the same small offset, so lap times are unaffected.~~ Wrong: the offset is the hold time, which differs per press. Replaced by Q-55: every timer event is timed when the button went down.

## Q-43: Config as a screen (agreed)

v2 opens Config with a long press on Splash, Oil, Key or Lock, and Config is modal over the user panel. With timing screens using long press for their own actions (Q-42), that path no longer works on every screen.

**Agreed:** Config is a screen.

- Always the last screen in the screen order, always enabled, in both mounts. It has no toggle and never appears in the Screens section.
- Reached like any other screen, by short presses.
- In view mode it shows a card (gear icon, `SETTINGS`, hint `long: open`). Long press activates it: the v2 Config menu opens, with its v2 grammar (short: next row, long: select).
- The Exit row, and Back from the main menu, deactivate it: the Config screen shows again in view mode. A short press then moves on to the first screen (wrapping).
- If nothing else is enabled (Dash only), Config is the only screen and the device starts on it.
- The v2 Default Panel setting (Oil or Config) is removed from both mounts: its row goes, `Settings::default_panel` goes, and the NVS key `cfg_system/default_panel` is no longer read (left in place, no migration write). A v2 device that had Config as default panel starts on Oil after the update.
- Q-08 changes with this: a long press during the splash no longer opens Config (it is ignored). A short press still skips the splash.

## Q-44: view and active mode (agreed)

**Agreed:** one button model on every screen, in both mounts.

- Every screen is in **view mode** when it is shown. A short press moves to the next screen in the screen order (wrapping); with only one screen, it does nothing.
- A screen either **has actions** (Config, Stopwatch, Lap Timer) or not (Oil, Readout, Pressure, Temperature, Warm-up, Session).
- **Long press on a screen with actions** activates it: **active mode**. While active, short and long presses belong to the screen. For the timers, long press deactivates (Q-42). For Config, long press is Select, and the Exit row or Back from the main menu deactivates (Q-43).
- **Long press on a screen without actions** does nothing but show it: the edge ring flashes grey for about 0.5 s.
- **The mode ring** shows the mode, at the edge of the round display, so it takes no layout space: none in view mode; a solid ring in the theme's accent colour while active; a grey flash for "no actions".
- **Overrides** (oil alarm, error, key, lock) taking over an active screen deactivate it: the screen comes back in view mode, a timer is stopped, the Config menu is closed (nothing is lost: Config saves every choice at once). A press meant for an alarm cannot land on a timer. Refined by Q-49 (errors wait while a screen is active), which Q-53 then superseded: every notification deactivates, as written here. Q-52 adds the reverse: a press meant for the screen cannot land on the notification.
- Applies to the Cluster mount too, so the default Cluster device changes from v2: a short press on Oil goes to the Config screen (v2: nothing), and a long press on Oil flashes the ring (v2: opens Config). Wokwi parts 3, 4, 5, 6, 7 and 9 change their Config entry to a short press then a long press, in the same commit as the navigator change.

## Q-45: leaving the Key and Lock panels (agreed)

With Config reached only through the screen order, a Key or Lock panel that stays up would block it.

| Option | For | Against |
|---|---|---|
| A. No actions: both presses do nothing; Config is reachable only once the line clears | Least navigator change | A line that stays on (for example a key warning while parked with the ignition on) blocks the screens and Config |
| B. **A short press dismisses the override until its line changes** | The screens and Config stay reachable | One more navigator state |

**Agreed: B** (Cluster only; the Dash mount ignores the lines).

- A short press on the Key or Lock panel dismisses that override and restores the current screen in view mode. Logs `[T] Override dismissed: Key` or `[T] Override dismissed: Lock`.
- A dismissed override comes back when its line goes off and on again, or, for Key, when the key state changes (present to not present, or back).
- While one override is dismissed, another that becomes active still shows (for example Lock while Key is dismissed).
- Restoration (after an error clears, an alarm clears or is acknowledged) skips dismissed overrides.
- Lights and the theme are not affected.

Refined by Q-46: Key and Lock are held notifications. The dismiss and re-arm rules above are the general ones; a long press on them dismisses every notification (it no longer flashes the grey ring).

## Q-46: notifications (agreed)

v2 has two mechanisms for what the system puts on the display: overrides (key, lock, driven by lines, resolved by priority, restored when they clear) and the error panel (a queue of log entries the user steps through; it owns the screen and the Error theme, and holds the lines until it is left). v2.1 added a third (the oil alarms, with acknowledge and re-fire) and a dismiss rule for Key and Lock. The alarm re-fire rule (Q-39) and the Key and Lock re-arm rule (Q-45) turned out to be the same rule written twice.

| Option | For | Against |
|---|---|---|
| A. Everything is a screen: overrides are screens enabled by the mount and navigated to automatically; errors are virtual screens built when they occur | One concept | A rotation has order, not priority, so a priority stack is needed anyway. Errors need a dynamic screen list. Every screen carries auto-navigation, conditional existence, dismiss and re-arm, and a theme override that only some use |
| B. **Two concepts: screens and notifications** | Screens are user-driven, ordered, persistent, with view and active mode. Notifications are system-driven, prioritised, transient. One rule set covers key, lock, oil alarms and errors; restoration and the error panel's special cases disappear | One new core module; the navigator is reworked (already planned in phase 1) |
| C. Keep overrides, alarms and errors separate | No rework of the documents | Four special cases in the navigator, with the same rule written twice |

**Agreed: B.**

- **A notification** has a source, a priority, a style (panel, colours, theme) and a lifetime:
  - **Held**: exists while its condition holds. Key present or key not present, lock, oil pressure low, oil temperature high.
  - **Latched**: exists until dismissed. Each error log entry.
- **What shows**: the highest-priority notification that is active and not dismissed; with none, the current screen. Restoration is not a separate step: it follows from this rule every pass.
- **Priority** (Q-37): oil pressure low, oil temperature high, errors (most severe first, then oldest), key, lock. The two alarms are separate notifications, shown one at a time, pressure first.
- **Short press**: dismisses the notification shown; the next one shows, or the current screen.
  - Held: dismissed until its condition clears and comes back (for Key also a change of key state). This is the one re-arm rule (Q-39, Q-45). No timeout.
  - Latched: the entry leaves the error log; a critical error keeps the Q-12 rule (acknowledged, listed until the log is cleared). Refined by Q-57: a press removes a critical error too. Latched entries also expire by level (Q-56).
- **Long press**: dismisses every notification (v2's error "clear all" and the alarm acknowledge as one gesture). Held ones re-arm as above. A long press on an alarm therefore also clears queued errors; accepted.
- **Theme**: the shown notification's theme (Error for the oil alarms and errors; the lights theme for key and lock), otherwise the lights theme. One pure function; the error panel no longer forces the theme itself.
- **Mount**: the profile switches sources on or off (Dash: key and lock off). Not in Config.
- **With screens**: a notification that shows deactivates an active screen (Q-44). The splash holds notifications back (Q-06).
- **Count**: only the error panel shows a count (`errors: N`, as v2). Key, Lock and the alarm panel show none.
- **Memory**: nothing is created or destroyed. The queue is derived every pass from fixed sources (three line flags, two alarm flags, the `ErrorLog` ring of 10) into a fixed-size array; dismiss state is a few flags. No heap.
- **Rendering**: the Key, Lock, Error and Oil alarm panels stay separate panel classes; the consolidation is in the rules.
- **Log lines**: the existing `[T]` strings stay where the event is the same (`Override: ...`, `Override cleared: ...`, `Restore: ...`, `ErrorPanel: ...`), so Wokwi part 1 does not change. A long press logs `Notifications: dismissed all` in addition.
- **Consequence for v2 behaviour**: a long press on the error panel used to clear the errors and then show an override that was still active (Key or Lock). It now dismisses those too, and the current screen shows. Wokwi part 2 step 11 changes with this; a held override comes back on its next condition change.
- Outside the model: the splash (a boot phase) and the fault screen (the device has stopped).

## Q-47: warning expiry (superseded by Q-56)

v2 removes a warning 10 s after it is reported, but a warning on the error panel stays until a press. In v2.1 the oil alarms rank above errors (Q-37) and errors wait while a screen is active (Q-49), so a warning can be reported while it cannot show. A sender fault raises one warning per episode, so a warning that expired unseen does not come back.

| Option | For | Against |
|---|---|---|
| A. **Expire 10 s after the warning first shows** | No warning is lost behind an alarm or an active screen | `ErrorLog` keeps a "first shown" time per entry |
| B. Keep v2: 10 s after it is reported | No change | A warning hidden behind an alarm or a lap timer run can go unseen |
| C. Never expire | Simplest rule | More presses after every passing glitch |

**Agreed: A.**

- A warning's 10 s starts when it first shows on the error panel. A warning that has never shown does not expire.
- A warning on screen stays until a press, as v2 (the panel does not close under the user).
- When the log is full, the v2 drop rule (lowest severity, then oldest) still applies, shown or not.
- Changes `ErrorLog::Expire` in `lib/core` (a `shown_at` per entry, set by the notification layer when the entry becomes the shown one). Host-tested.

Superseded by Q-56 (2026-12-09): the start at first show stays; the time depends on the level, and a notification on screen also expires.

## Q-48: implausible sender on the screens (agreed)

v2 holds the last good value when a sender reads implausible (open or shorted), so the needle does not drop to zero on a glitch. On a numeric screen a held value looks live: a broken wire would show a normal pressure with no alarm (an implausible reading cannot fire one).

| Option | For | Against |
|---|---|---|
| A. Hold everywhere, as v2 | No change | A stale number looks live |
| B. **Numbers show `--`, needles hold** | A stale number is never shown; gauges keep the v2 look | Two rules for one reading |
| C. Numbers `--`, needles drop to the scale minimum | One rule | Changes the v2 gauge; a dropped needle looks like a real zero |

**Agreed: B.**

- Every number on a screen and on the oil alarm panel shows `--` while its sender is implausible, as it does before the first reading. Gauge needles (Oil, Pressure, Temperature) hold the last good value, as v2.
- `OilReadings` gains `pressure_plausible` and `temperature_plausible`, copied from `AnalogChannel::Plausible()`; `has_pressure` and `has_temperature` keep meaning "a value exists". A value is valid when both are true. The alarm (requirements section 4 item 5), the engine detector (Q-29) and the session extremes use validity.
- Session minimum and maximum are not updated while a value is invalid.

## Q-49: which notifications deactivate an active screen (superseded by Q-53)

Agreed 2026-12-08, superseded 2026-12-09 by Q-53: every notification takes over at once. Kept for the record.

Q-44 had every notification deactivate an active screen. Errors include passing device warnings: a sensor glitch would stop a lap timer run, and the "Saving settings failed" warning raised by Config's own save would close the Config menu.

| Option | For | Against |
|---|---|---|
| A. All notifications, as Q-44 | One rule | A device warning ends a lap run or closes Config |
| B. **Oil alarms, key and lock; errors wait** | Engine hazards and car warnings still take over at once; device warnings show when the user is done | Errors have a second hold-back rule (as for the splash, Q-06) |
| C. Oil alarms only | Least interruption | A key or lock warning waits behind a running timer |

**Agreed: B.**

- While a screen is active, error notifications are held back, as they are during the splash (Q-06). They show once the screen is deactivated (its own long press, Exit, or an oil alarm, key or lock notification).
- An oil alarm, key or lock notification deactivates an active screen as in Q-44.
- Held-back warnings do not expire (Q-47).
- The mount confirmation's failed save: the warning shows after the user leaves Config.

## Q-50: blinking key and lock lines (agreed)

The car's lock lamp (and possibly a key lamp) blinks. In v2 the lines have a 30 ms debounce, so a blinking line shows and hides its panel at the blink rate. In v2.1 a dismissed held notification re-arms when its line goes off and on again (Q-45, Q-46), so a dismiss would never stick on a blinking line.

**Agreed:** a hold on the key present, key not present and lock lines: a line counts as on from its first debounced edge until it has been off for 2 s (`LINE_OFF_HOLD_MS` in `lib/core`). The lights line is not held.

- A blinking line therefore reads as one steady "on", shows its panel steadily, and a dismiss sticks until the lamp has been dark for 2 s.
- Clearing is 2 s later than in v2: `[T] Override cleared: ...` comes 2 s after the line drops. Key present to not present shows the green key for up to 2 s more (present wins while both read on, v2).
- Both mounts sample the lines; only the Cluster profile acts on them (Q-24).
- The blink period of the real lamp is measured on the bench (V-29); 2 s must exceed the longest off phase.

## Q-51: backlight floor during an oil alarm (agreed by default)

`Brightness` and `Night Brightness` allow 0 % (backlight off). An oil alarm on a dark display is not seen.

**Agreed:** while an oil alarm shows, the backlight is at least 50 %; it returns to the setting when no alarm shows. Other notifications use the setting. Raised in the review of 2026-12-08 as a default; no objection.

## Q-52: a press in progress when a notification shows (agreed)

`ButtonFsm` reports a short press on release and a long press while the button is still held. A press that starts on a screen can therefore complete on a notification that showed meanwhile: a lap press released onto a pressure alarm acknowledges the alarm before the driver has seen it, and a long press held through an alarm dismisses every notification. Q-44 kept a press meant for an alarm off the timer, but not the reverse.

**Agreed:** any notification cancels the press in progress.

- When a notification shows, over a screen or in place of another notification, the press in progress is cancelled: no short press on its release, no long press while it is still held. The button must be released and pressed again.
- A press that completes in the same loop pass as the notification shows is cancelled too.
- Whatever the press was for on the screen or notification before is not done: a lap is not marked, a timer is not started or stopped by it, a Config choice is not made, a notification is not dismissed. Actions left unfinished stay unfinished (a running timer is stopped by the notification itself, Q-53).
- A long press that fired before the notification showed has already acted; there is nothing left to cancel.
- `ButtonFsm` gains a cancel: the press in progress is dropped and nothing is reported until the button is released. The button timing is unchanged. Logs `[T] Button: cancelled` when a press was in progress.

Extended by Q-58 to every change of what is shown that the press did not cause.

## Q-53: notifications take over every screen (agreed)

Q-49 held errors back while a screen was active, so a device warning would not end a lap run or close Config. In the review of 2026-12-09 that was reversed for safety: with errors held back, a sender fault during a lap timer run gave no sign at all (an implausible reading cannot fire an alarm, and the Lap Timer screen shows no oil values).

**Agreed:** no screen, active or not, holds a notification back.

- Every notification (oil alarms, errors, key, lock) shows over any screen as soon as it is the top notification, and deactivates an active screen: a running timer stops, the Config menu closes (Config saves every choice at once, so nothing is lost). The screen returns in view mode when no notification is left.
- Accepted costs: a passing sensor warning ends a lap timer run; the "Saving settings failed" warning closes the Config menu that caused it, including after a failed mount save.
- The splash is a boot phase, not a screen: notifications still wait for it to finish (Q-06).
- Supersedes Q-49. Q-44's original rule (every notification deactivates) stands.

## Q-54: no oil pressure after power-on (agreed caveat)

The pressure alarm arms only once the engine has run since power-on (Q-38), and "running" needs at least 0.3 bar for 2 s (Q-29). An engine that never builds that pressure (no oil after an oil change, a failed pump, a sender wired wrong) therefore never arms the alarm: the case it should catch most is the one it cannot see. Oil pressure alone cannot tell this from an engine that has not been started.

**Agreed:** accepted as a documented caveat for v2.1.

- Stated in the requirements (section 4) and in the install guide's checks before driving (V-26): after starting, confirm the pressure reading rises.
- The gauges and numbers still show the low value in the danger colour, since danger colouring uses the threshold and not the arming (Q-40).
- `test_oil_alarm` has a case that documents it: an engine that never reaches 0.3 bar never fires the alarm.

## Q-55: when a timer press is timed (agreed)

Q-42 marked a lap when the short press is recognised, on release. The time between press and release (the hold) differs per press, from about 50 ms up to the long-press time, so lap times carried that difference, which shows at tenths. A long press that stops the stopwatch added the whole long-press time.

**Agreed:** every timer event (start, stop, lap, and the stop on a deactivating long press) is timed at the moment the button went down for that press. `ButtonFsm` reports when the completed press started. A press cancelled by a notification is not timed (Q-52); the notification stops the timer at the moment it shows.

## Notification review of 2026-12-09

The creator's summary of the model (screens; notifications as held or latched; latched expiry by level; a list ordered by level) was checked against Q-44 to Q-55. It matches, with these outcomes:

- **Held notifications keep the short-press dismiss (Q-45, Q-46), confirmed.** Without it, an oil alarm that never clears (a threshold or calibration set wrong, a hot idle at the threshold) would block Config, where it is fixed; a blinking lock lamp or a flat key fob battery would block the screens for the whole drive. The dismiss does not loop: a dismissed held notification stays hidden while its condition holds, and re-arms only when the condition clears by its clearing rule (oil: the margin for 2 s, Q-39; key and lock: line off for 2 s, Q-50) and then comes back. The same clearing rule closes a notification that was not dismissed.
- **Long press dismisses every notification (Q-46), confirmed.**
- **Priority (Q-37), confirmed:** oil pressure, oil temperature, errors (most severe first, then oldest), key, lock.
- Latched expiry changes (Q-56), and so does the press on a critical error (Q-57).

## Q-56: error notification expiry by level (agreed)

Q-47 expired warnings only, 10 s after they first show, and kept a warning on screen until a press. The creator's model expires every latched notification by level, so a passing fault does not need a press.

| Option | For | Against |
|---|---|---|
| A. Keep Q-47 | No change | Every error needs a press; a warning on screen waits for one |
| B. **By level, from first show, also on screen: warning 3 s, error 5 s, critical never** | Passing faults clear themselves; a critical one still needs the user | The error panel can close while the user reads it; errors expire for the first time (v2: never) |
| C. By level, from when it is reported | Simplest timing | An entry behind an oil alarm or the splash expires unseen |

**Agreed: B.**

- The time starts when the entry first shows on the error panel (`shown_at`, as Q-47). An entry that has not shown yet (behind an oil alarm or the splash) does not expire.
- Warning: 3 s. Error: 5 s. Critical: never; it leaves only by a press (Q-57).
- An entry on screen expires too; the next one shows, or the current screen. Logs as a v2 expiry.
- A press before the time is up dismisses as before (Q-46).
- When the log is full, the v2 drop rule (lowest severity, then oldest) still applies, shown or not.
- Changes `ErrorLog::Expire` in `lib/core`: a time per level, errors expire too. `test_error_log` cases change (v2: errors and criticals never expire). Host-tested.
- Wokwi: parts 2 and 6 press on the error panel about 1 s after it shows, inside the 5 s; check during V-01 that the slow simulated loop keeps that margin.

## Q-57: a press on a critical error (agreed)

v2 (Q-12) acknowledges a critical error on a press: it stays listed until the log is cleared, and an acknowledged critical is not shown again.

| Option | For | Against |
|---|---|---|
| A. Keep Q-12 | A critical fault stays on record in the log | A third entry state (acknowledged) in the log and the notification layer |
| B. **A press removes it, as any other error** | One rule for every latched notification; no acknowledged state | A critical fault leaves no trace once pressed, except the serial log |

**Agreed: B.**

- A short press removes the critical error shown; a long press removes every entry (Q-46).
- A critical error never expires (Q-56): it leaves only by a press.
- The acknowledged state goes from `ErrorLog` and from the notification layer. Q-12 stays the v2 rule; in v2.1 only its "short press removes the viewed error" part remains.

## Q-58: a press in progress when what is shown changes (agreed)

Q-52 cancels a press when a notification shows. The reverse was open: a press started on a notification that completes after the notification has gone lands on the screen underneath. A long press held to dismiss all from an oil alarm that clears itself during the hold would activate the screen below: on the Stopwatch in view mode that resets it, on Config it opens the menu. The same happens when an error entry expires during a press (Q-56), or when the splash ends during a long press.

| Option | For | Against |
|---|---|---|
| A. **Any change of what is shown that the press did not cause cancels it** | One rule: a press acts only on what was on screen when it went down. Covers alarms clearing, errors expiring or being replaced, the key state changing, the splash ending | The user presses again more often in rare cases |
| B. Only a notification showing (Q-52 as written) | No change | A press can land on a screen the user did not press on; accepted as an edge case |

**Agreed: A.** Extends Q-52.

- What is shown is the panel on screen and, for a notification, which one: its source, the error entry (by its serial) and the key state. A change in any of these that the press did not cause cancels the press in progress, and drops a press that completes in the same pass.
- Changes caused by the press do not cancel anything: the next notification or the screen after a dismiss, the next screen after a short press, a mode change.
- The splash ending (by itself) is such a change. A short press skipping the splash has already completed, so there is nothing to cancel.
- Logged as `[T] Button: cancelled`, as Q-52.
- Implemented in the navigator's pass order: the notification decision without the press first, then the press ([architecture.md](architecture.md#the-pass-in-order)).

## Q-59: the Dash pod (agreed: not in v2.1)

The Dash mount assumes the device sits in its own round pod on the dashboard, but nothing in v2.1 designs the pod: no enclosure, display bezel, mount or button position.

| Option | For | Against |
|---|---|---|
| A. **Non-goal; the install guide covers fitting the device into a pod** | v2.1 stays a firmware and wiring release; the pod can be bought or made to taste | No reference enclosure |
| B. A pod design work item (enclosure, bezel, mount, printable files) | Complete kit | Mechanical design is a different project, with its own iterations at the car |
| C. Requirements for a pod only (display opening, button reach, cable entry, shading) | Guides whoever makes one | Still no pod |

**Agreed: A.** Listed under the non-goals in [README.md](README.md). The install guide (V-26) covers fitting the board, display and button into a pod, and routing and connecting the wiring.

