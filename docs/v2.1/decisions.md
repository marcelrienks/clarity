# v2.1 decisions

The scope of v2.1 and the decisions it needs, each with its options and a recommendation. When one is agreed, add a line to [../decisions.md](../decisions.md) with the date and mark it here as agreed. Behaviour-changing work in [plan.md](plan.md) names the decision it waits for.

IDs continue from v2 (the last v2 decision is Q-21).

## Scope (agreed 2026-12-07)

From the product review of the first proposal:

| Topic | Agreed |
|---|---|
| Purpose | A personal project, built for its creator, not for sale. Value is what the creator wants it to do. |
| Installs | A device is installed in one place only: in the cluster, or outside it (on the dash most likely, but not limited to it). Never both, never two devices sharing a sender. |
| Cluster mount | Replicates the stock gauge position; extras (such as more oil screens) are the user's choice. |
| Dash mount | Does not replicate the cluster. Only new and extra screens, one of which is the oil pressure and temperature screen. |
| Screens | The user enables the screens they want; a short press moves between them. The device does not change screens by itself, except for overrides. |
| Oil alarms | An oil pressure and an oil temperature override, in both mounts, with user-set thresholds (Q-36). |
| Key and lock | With the ignition off they cannot show: accepted. Powering the device from the key and lock signals is investigated (Q-41). |
| Install guide | Part of v2.1, a requirement, not a prerequisite ([requirements.md](requirements.md#12-install-guide)). |
| Timing screens | Stopwatch and timing screens are part of v2.1, as its last screen phase, so later value can build on them (Q-28, Q-42). |
| Sessions | When a session resets is decided after the core of v2.1 is complete (Q-30). |

## Summary

| ID | Question | Status | Recommendation or decision | Blocks |
|---|---|---|---|---|
| Q-22 | How is the installation chosen? | **Agreed** | One runtime setting, the mount | everything |
| Q-23 | How does a mount change take effect? | **Agreed** | Confirmation view, then save and restart at once; no restart if the save failed | V-04, V-06 |
| Q-24 | What do the vehicle lines do in the Dash mount? | **Agreed** | Key and lock are ignored; lights still set the theme; errors as v2 | V-03 |
| Q-25 | How are screens chosen? | Open | Fixed order, an enable mask per mount; Oil always on in Cluster | V-11, V-12 |
| Q-26 | Does the Cluster mount go back to Oil by itself? | **Agreed** | No. What is shown is the user's choice; the oil alarms cover safety | — |
| Q-27 | Which screen does the Dash mount start on? | Open | The first enabled screen; Default Panel is hidden in Dash | V-12 |
| Q-28 | What does the button do on a screen? | Open, must be decided in v2.1 | Short: next screen. Long: Config. A grammar for the timing screens before phase 6 | V-11, V-19 |
| Q-29 | How is "engine running" detected? | Open | From oil pressure, with hysteresis | V-07 |
| Q-30 | What is a session and when does it reset? | Deferred until the core of v2.1 is done | Provisional: one engine run; min and max after a settle time; RAM only | V-14 |
| Q-31 | When is the oil "warm"? | Open | A setting: 60, 70, 80, 90 °C, default 80 | V-15 |
| Q-32 | Does the pod use the same display? | Open | Yes, 240 x 240 GC9A01; a larger display is a later project | V-16 onwards |
| Q-33 | Do the unit settings apply now? | Open | Yes, to the numeric readouts and alarm options; gauges stay in bar and °C | V-10, V-13 |
| Q-34 | Where do the large digits come from? | Open | A generated digits-only font | V-16 |
| Q-35 | Separate brightness at night? | Open | Optional, last phase | V-23 |
| Q-36 | Oil pressure and temperature overrides? | **Agreed** | Yes, both mounts, thresholds set by the user | phase 2 |
| Q-37 | Where do the oil alarms sit in the display priority? | Open | Above errors, key and lock; pressure above temperature | V-10 |
| Q-38 | When may the pressure alarm fire? | Open | Only once the engine has run since power-on | V-08 |
| Q-39 | How does an oil alarm clear? | Open | By itself on recovery with a margin, or by a press (acknowledge) | V-08, V-10 |
| Q-40 | Alarm thresholds: options, defaults, link to the gauges | Open | Pressure 0.3 to 1.5 bar, default 0.5; temperature 90 to 120 °C, default 100; the gauge danger zones follow them | V-09 |
| Q-41 | Should the device get power from the key and lock signals? | Open | Not in the core of v2.1; measure the boot time first | V-24 |
| Q-42 | Which timing screens, and what do they do? | Open, before phase 6 | At least a stopwatch and a lap timer | V-19 to V-21 |

## Q-22: how the installation is chosen (agreed)

The device must work in two places with different duties. In the cluster it must replicate the stock gauge, including the key and lock warnings. Outside it, it must not.

| Option | For | Against |
|---|---|---|
| A. A build flag per mount (two firmware images) | Smallest code in each image | Two images to release and flash. Doubles the `test-wokwi*` envs and the Wokwi CI minutes. The hardware is the same. |
| B. Screens only: the user enables or disables each screen, including key and lock | One mechanism | Key and lock are overrides driven by input lines, not screens the user visits, so they still need their own switches: the mount comes back as several toggles. Allows unsafe mixes: a cluster install with the Oil screen off has no oil gauge. Mixes an install-time fact with a daily preference. |
| C. **One runtime mount setting, plus screen toggles inside each mount** | One image. The mount fixes the duties (overrides, home, which screens are allowed); the toggles only choose among safe screens. Each mechanism matches how often it changes. | Two concepts to explain instead of one |

**Agreed: C.** The mount is a `Settings` field stored in NVS, read once at boot (see Q-23). The rules that follow from it are a `constexpr` profile in `lib/core`. `Dash` names every install outside the cluster. Reconsider A only if the pod ends up on different hardware (Q-32).

## Q-23: applying a mount change (agreed, with a confirmation)

The mount changes which panels may be shown, which overrides act, and which Config rows exist. Changing all of that while the device runs means resetting the navigator in whatever state it is in (key override showing, Config open, error panel up).

| Option | For | Against |
|---|---|---|
| A. Live: reset the navigator and reload | No restart | A new path that only this setting uses, with states (an override on screen, the error panel up) that are hard to test |
| B. Next boot, like Default Panel today | Simplest. Has a precedent (Default Panel already applies from the next boot) | The menu shows a mount that is not running. The device is normally powered from the ignition, so "next boot" may be the next drive |
| C. **Save, then restart at once** | Boot is the only code path that reads the mount. A software restart is not a crash for `BootGuard` (`ESP_RST_SW` is `ResetClass::Other`) and queues no warning. Costs one splash | A 2 s blank and splash |

**Agreed: C, behind a confirmation step** that highlights what changes, so the user understands what they are switching between. Details in [requirements.md](requirements.md#1a-mount-confirmation):

- Choosing the other mount opens a `Change mount?` view in the warning colour, with a highlighted block saying what changes (key and lock warnings on or off, what home is) and two rows, `Cancel` (highlighted first) and `Restart as <mount>`.
- The confirmation is a `ConfigMenu` state, so it is host-tested with the rest of the menu.
- The restart happens only after the save succeeded. If the save failed (`NvsWriteFailed` or `NvsUnavailable`), a restart would come back in the old mount, so the device stays up and the usual "Saving settings failed" warning shows.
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

## Q-25: choosing screens

| Option | For | Against |
|---|---|---|
| A. **Fixed order, one enable bit per screen, one mask per mount** | Simple to store (one int per mount), simple to show (a toggle per screen), predictable order | The user cannot reorder |
| B. A user-ordered list | Any order | Needs an ordering UI on a one-button device; more NVS |

**Recommendation: A.**

- Cluster: Oil is home and always enabled; it does not appear as a toggle. The extra screens are off by default.
- Dash: every screen is a toggle. Default enabled: Oil, Readout, Warm-up, Session (see [screens.md](screens.md)). Turning off the last enabled screen is refused.
- Each mount keeps its own mask, so switching mount and back restores the user's choice.
- `SCREEN_ORDER` is append-only, so the timing screens (phase 6) take the next bits.

## Q-26: return to Oil in the Cluster mount (agreed: no)

The first proposal had a timer that loaded the Oil screen after 30 s with no press.

**Agreed: no timer.** Which screens are enabled, and which one is shown, is the user's choice; they accept that a short press moves away from the Oil screen. The safety reason for the timer (a dangerous reading hidden behind another screen) is covered by the oil alarms (Q-36), which take over any screen. `ReturnTimer`, the `Return to Oil` setting and `[T] Screen: auto return` are dropped.

## Q-27: the Dash start screen

**Recommendation:** the first enabled screen in screen order. Default Panel stays a Cluster-only row (Oil or Config). Not remembered across boots: storing the last screen on every press would wear the flash.

## Q-28: the button on a screen

The device has one button. v2 uses short press for nothing on the Oil panel and long press for Config everywhere except Config and Error. The timing screens are in v2.1 (scope), so the grammar must leave room for a screen's own action before phase 6.

| Option | For | Against |
|---|---|---|
| A. Short: next screen. Long: Config. On every screen | One rule everywhere; no `ButtonFsm` change | No room for a screen's own action (stopwatch start and stop, lap, reset) |
| B. Short: next screen. Long: the screen's own action, else Config | Allows one action | Config unreachable from a screen with an action; inconsistent |
| C. Add a double press | More gestures | A short press must wait for a possible second press (about 300 ms), so every short press feels slower. Changes `ButtonFsm` and its tests. Could be limited to screens with actions |
| D. Add a very long press for Config (2 x long-press time) | Frees long press for actions | Long press must then fire on release, not while held: changes the v2 rule and the Wokwi scenarios |
| E. A control mode on screens with actions: long press enters it (the screen shows that it is in control mode), then short and long are the screen's actions, and a timeout or a menu row leaves it | Keeps A everywhere else, no `ButtonFsm` change | One more state to show and test; Config is two steps away on those screens |

**Recommendation:** A for phases 1 to 5. Decide between C (limited to timing screens) and E together with Q-42, before phase 6 starts.

## Q-29: engine running

Several features need to know when the engine runs: the pressure alarm (Q-38) and the sessions. The board has no ignition or engine speed input, but oil pressure is a good proxy: it is near 0 bar with the engine off and well above it at idle.

**Recommendation:** running starts when pressure is at least 0.3 bar for 2 s, and ends when it is below 0.2 bar for 5 s. No valid pressure reading (sensor not ready, or implausible) counts as "not running" for the start condition and freezes the state while running. Values are constants in `lib/core` (`ENGINE_RUN_*`), to be checked on the bench (#57 to #63 do not cover this; add a bench check). Log `[T] Engine: running` and `[T] Engine: stopped`. Needed in phase 2 for the pressure alarm.

Note: a loss of oil pressure looks the same as the engine stopping. That is why the pressure alarm does not use "running" to decide whether it fires, only "has run since power-on" (Q-38).

## Q-30: sessions (deferred)

**Deferred** until the core of v2.1 is complete. The provisional rules, enough to build the Warm-up and Session screens:

- A session starts when the engine starts (Q-29) and ends when it stops.
- Run time counts from the start. Minimum and maximum pressure and temperature are collected while running, after a 10 s settle time (skips the start-up pressure spike and the cold-start minimum).
- A new start resets the session.
- Nothing is stored in NVS. A power cycle starts empty.

Questions for the later decision: does a short stop (a stall, a fuel stop) continue the session or start a new one; is a session per engine run, per drive or per track outing; should the last session survive a power cycle (the first NVS write that is not a user action); is there a manual reset (needs Q-28).

## Q-31: oil warm

**Recommendation:** a setting `Warm At` under Oil Temp., options 60, 70, 80 and 90 °C, default 80 °C. The Warm-up screen counts from the session start until the temperature reaches it. Log `[T] Warm-up: reached`.

## Q-32: pod hardware

**Recommendation:** v2.1 assumes the same board and the same 240 x 240 round GC9A01 outside the cluster. A 1.28 inch display is small for a dash-top pod (the Sport Chrono dial is about 60 mm). A larger round display (for example 2.1 inch, 480 x 480) means a new display driver, new draw buffer sizing (PSRAM) and every layout scaled: a separate project after v2.1. Keep all v2.1 layouts in one place per screen so they can be scaled later. The install guide covers the pod with the 1.28 inch display.

## Q-33: units

Q-03 kept the unit settings with no visible effect, waiting for a numeric readout. v2.1 adds numeric readouts.

**Recommendation:** numeric values on every screen, on the oil alarm panel and in the alarm threshold options honour Pressure Unit (bar, PSI, kPa) and Temperature Unit (C, F), through the conversions already in `core::units.h`. Gauge scales stay in bar and °C (they have no numbers on them). Thresholds are stored in bar and °C. Q-03 is then superseded: record that in [../decisions.md](../decisions.md).

## Q-34: large digits

The largest font enabled today is Montserrat 24. A readout readable at a glance needs digits of about 48 to 64 px.

| Option | Flash | Note |
|---|---|---|
| Enable `LV_FONT_MONTSERRAT_48` | ~60 to 80 KB (full ASCII) | Simplest |
| **Generate a digits-only font with `lv_font_conv`** (`0123456789.-:` plus the unit letters) | a few KB per size | One more generated asset under `src/fonts`, like the icons |

**Recommendation:** the generated font, one size (56 px) for the main value. Flash is not short (722 KB of 4.1 MB), so either is acceptable; the generated font keeps the build lean and is the only option if a 64+ px size is wanted. Until it exists (phase 5), the oil alarm panel uses Montserrat 24.

## Q-35: night brightness

The pod sits in sunlight by day and in the driver's view at night, more so than the cluster.

**Recommendation:** optional, in the last phase. A `Night Brightness` setting (same options as Brightness) used while the lights line is on. Applies to both mounts.

## Q-36: oil alarms (agreed)

**Agreed:** in the same way that key, lock and lights override any screen, an oil pressure override and an oil temperature override, active in both mounts, with thresholds the user sets in Config. The open details are Q-37 to Q-40.

## Q-37: priority of the oil alarms

| Option | For | Against |
|---|---|---|
| A. **Oil pressure, oil temperature, errors, key, lock** | A live engine hazard is never hidden. The error panel needs a press to clear and can hold a warning about the device (a reset, a failed save) for a long time; it should not hide low oil pressure | A sensor warning and an alarm at once: the alarm hides the warning until it clears or is acknowledged |
| B. Errors, oil alarms, key, lock | Device faults first, as v2 | A queued warning (for example a reset warning from earlier) hides a live alarm until the user clears it |
| C. Errors, key, lock, oil alarms | Least change to v2 | Key not present or lock (Cluster) hides the alarm |

**Recommendation: A.** Pressure above temperature: no pressure damages the engine within seconds, high temperature within minutes. An implausible sender cannot fire an alarm (requirements section 3 item 5), so the error panel still shows sender faults.

## Q-38: when the pressure alarm may fire

Oil pressure is near 0 bar whenever the engine is off, so "pressure below the threshold" alone would show the alarm every time the ignition is on before the engine starts.

| Option | For | Against |
|---|---|---|
| A. Always, like the stock warning lamp | Simple, matches the car | Takes over the display at every ignition-on until the engine starts, and hides the key panel then |
| B. Only while the engine is running (Q-29) | No alarm with the engine off | A loss of oil pressure looks like the engine stopping: the alarm would clear itself 5 s after the failure it is there to show |
| C. **Only once the engine has run since power-on; then whenever pressure is low** | No alarm before the first start. A stall or a loss of pressure while driving fires it and it stays | After a normal stop with the ignition still on, the alarm shows until acknowledged or the ignition goes off. With ignition power, key off and engine stop happen together, so this is rare |

**Recommendation: C**, with a 1 s confirmation time so a single noisy sample does not fire it. After an acknowledged alarm, it fires again only once the pressure has recovered and dropped again (Q-39), so a stalled engine does not re-fire it every second.

## Q-39: clearing an oil alarm

**Recommendation:**

- **By itself**, when the value has recovered past a margin for 2 s: pressure above threshold + 0.2 bar, temperature below threshold - 5 °C. The margin stops a value sitting at the threshold from flickering the alarm. Logs `[T] Oil alarm: cleared`; the panel below returns (as v2 restoration).
- **By a press**, short or long: the alarms shown are acknowledged and hide. Logs `[T] Oil alarm: acknowledged`. An acknowledged alarm fires again only after its value has recovered and crossed the threshold again. The value stays in the danger colour on the screens, so the user still sees it.
- Long press does not open Config from the alarm panel: acknowledge first. This keeps one rule (any press acknowledges) and avoids opening Config by accident while reacting to an alarm.

## Q-40: alarm thresholds

| Setting | Section | Options | Default | Why the default |
|---|---|---|---|---|
| `Alarm Below` | Oil Press. | 0.3, 0.5, 0.8, 1.0, 1.5 bar | 0.5 bar | The v2 danger zone |
| `Alarm Above` | Oil Temp. | 90, 100, 110, 120 °C | 100 °C | The v2 danger zone; 120 °C is the top of the gauge |

**Recommendation:**

- No `Off` option: the alarms are the safety feature that lets screens be the user's choice (Q-26).
- The gauge danger zones and the danger colour of every value follow the thresholds, so one setting defines "danger". The defaults keep the v2 gauges unchanged.
- Options shown in the selected unit (Q-33), stored in bar and °C.
- Check on the bench whether 100 °C is normal for this engine under load; if so, raise the default.

## Q-41: power from the key and lock signals

With the ignition off the device is off, so Key not present and Lock cannot show. This is accepted (scope). This question is whether to go further.

| Option | For | Against |
|---|---|---|
| A. **Ignition power only** (v2.1 core) | No extra hardware. No drain with the car parked | Key not present and Lock never show with the ignition off |
| B. Power from the ignition, key and lock lines, joined by diodes | The device wakes when the cluster shows a key or lock warning | The lock light on many cars blinks, which would power-cycle the device at every blink. The device draws about 120 mA while any line is on (not measured): an immobiliser light that stays on drains the battery |
| C. B plus a self-hold: a free GPIO (for example 13, 14, 19 or 21) drives a MOSFET that keeps the power on for N seconds after the last line drops | Survives a blinking line; the firmware decides when to let go | More hardware; a firmware path that only matters with the ignition off |

Boot time matters for B and C: the override must show before the warning has gone. The boot already skips the splash when key or lock is active at power-on (v2). The ROM and bootloader, the image check and the display and LVGL start take an estimated 0.5 to 1 s before the first panel, not measured.

**Recommendation:** A for the core of v2.1. Measure power-on to first panel on the real board (V-26), and check whether the car's lock light blinks. Decide between A and C after that; C would be an optional item (V-24) with a hardware change in the install guide.

## Q-42: timing screens

Part of v2.1 (scope), phase 6. To decide before phase 6, together with Q-28:

- Which screens: stopwatch, lap timer (lap times, best lap), others.
- What the button does on them (Q-28 options C or E).
- Whether a running stopwatch keeps running when the user moves to another screen, or under an override.
- Whether anything is kept across a power cycle (default: no, as sessions).
- Whether a session (Q-30) and a timer interact, for example a lap timer that starts with the engine.

No recommendation yet.
