# v2.1 decisions (open)

The decisions v2.1 needs, each with its options and a recommendation. None is agreed yet. When one is agreed, add a line to [../decisions.md](../decisions.md) with the date and mark it here as agreed. Behaviour-changing work in [plan.md](plan.md) names the decision it waits for.

IDs continue from v2 (the last v2 decision is Q-21).

| ID | Question | Recommendation | Blocks |
|---|---|---|---|
| Q-22 | How is the installation chosen? | One runtime setting, the mount | everything |
| Q-23 | How does a mount change take effect? | Save, then restart at once; no restart if the save failed | V-04 |
| Q-24 | What do the vehicle lines do in the Dash mount? | Key and lock are ignored; lights still set the theme; errors as v2 | V-03 |
| Q-25 | How are screens chosen? | Fixed order, an enable mask per mount; Oil always on in Cluster | V-06, V-07 |
| Q-26 | Does the Cluster mount go back to Oil by itself? | Yes, after 30 s with no press (Off, 10, 30, 60 s) | V-09 |
| Q-27 | Which screen does the Dash mount start on? | The first enabled screen; Default Panel is hidden in Dash | V-07 |
| Q-28 | What does the button do on a screen? | Short: next screen. Long: Config. No per-screen actions in v2.1 | V-06, V-16 |
| Q-29 | How is "engine running" detected? | From oil pressure, with hysteresis | V-10 |
| Q-30 | What is a session and what is kept? | One engine run; min and max after a settle time; kept in RAM only | V-10 |
| Q-31 | When is the oil "warm"? | A setting: 60, 70, 80, 90 °C, default 80 | V-11 |
| Q-32 | Does the pod use the same display? | Yes, 240 x 240 GC9A01; a larger display is a later project | V-12 onwards |
| Q-33 | Do the unit settings apply now? | Yes, to the numeric readouts; gauges stay in bar and °C | V-12 |
| Q-34 | Where do the large digits come from? | A generated digits-only font | V-12 |
| Q-35 | Separate brightness at night? | Optional, last phase | V-15 |

## Q-22: how the installation is chosen

The device must work in two places with different duties. In the cluster it must replicate the stock gauge, including the key and lock warnings. On the dash it must not.

| Option | For | Against |
|---|---|---|
| A. A build flag per mount (two firmware images) | Smallest code in each image | Two images to release and flash. Doubles the `test-wokwi*` envs and the Wokwi CI minutes. The hardware is the same. |
| B. Screens only: the user enables or disables each screen, including key and lock | One mechanism | Key and lock are overrides driven by input lines, not screens the user visits, so they still need their own switches: the mount comes back as several toggles. Allows unsafe mixes: a cluster install with the Oil screen off has no oil gauge. Mixes an install-time fact with a daily preference. |
| C. **One runtime mount setting, plus screen toggles inside each mount** | One image. The mount fixes the duties (overrides, home, which screens are allowed); the toggles only choose among safe screens. Each mechanism matches how often it changes. | Two concepts to explain instead of one |

**Recommendation: C.** The mount is a `Settings` field stored in NVS, read once at boot (see Q-23). The rules that follow from it are a `constexpr` profile in `lib/core` ([architecture.md](architecture.md#mount-and-profile)). Reconsider A only if the pod ends up on different hardware (Q-32).

## Q-23: applying a mount change

The mount changes which panels may be shown, which overrides act, and which Config rows exist. Changing all of that while the device runs means resetting the navigator in whatever state it is in (key override showing, Config open, error panel up).

| Option | For | Against |
|---|---|---|
| A. Live: reset the navigator and reload | No restart | A new path that only this setting uses, with states (an override on screen, the error panel up) that are hard to test |
| B. Next boot, like Default Panel today | Simplest. Has a precedent (Default Panel already applies from the next boot) | The menu shows a mount that is not running. The device is normally powered from the ignition, so "next boot" may be the next drive |
| C. **Save, then restart at once** | Boot is the only code path that reads the mount. A software restart is not a crash for `BootGuard` (`ESP_RST_SW` is `ResetClass::Other`) and queues no warning. Costs one splash | A 2 s blank and splash |

**Recommendation: C.** Details:

- The restart happens only after the save succeeded. If the save failed (`NvsWriteFailed` or `NvsUnavailable`), a restart would come back in the old mount, so the device stays up and the usual "Saving settings failed" warning shows.
- No extra confirmation row. Choosing the other value in the Mount option list is already a deliberate long press, and switching back is the same action. If a confirmation is wanted later, it is a `ConfigMenu` change only.
- Log `[T] Mount change: restarting` before the restart, and `[T] Mount: Cluster` or `[T] Mount: Dash` at every boot.

## Q-24: vehicle lines in the Dash mount

| Line | Cluster | Dash (recommended) | Why |
|---|---|---|---|
| Key present, key not present | Override: key panel | Ignored | The cluster still shows the key warning in its stock place. A pod that took over the screen for it would hide the oil data. |
| Lock | Override: lock panel | Ignored | Same |
| Lights | Day or Night theme | Day or Night theme | Night red matches the dash lighting wherever the device sits |
| Errors | Error panel | Error panel | The error panel is about this device and its sensors, not the car |

The lines may be unwired in a pod install. They have pull-downs, so an unwired line reads inactive; ignoring them makes that irrelevant.

Alternative considered: use key present as "ignition on" to start a session. Rejected for v2.1 because oil pressure already tells whether the engine runs (Q-29) and needs no extra wire.

## Q-25: choosing screens

| Option | For | Against |
|---|---|---|
| A. **Fixed order, one enable bit per screen, one mask per mount** | Simple to store (one int per mount), simple to show (a toggle per screen), predictable order | The user cannot reorder |
| B. A user-ordered list | Any order | Needs an ordering UI on a one-button device; more NVS |

**Recommendation: A.**

- Cluster: Oil is home and always enabled; it does not appear as a toggle. The extra screens are off by default, so a v2.1 device behaves as v2 until the user enables one.
- Dash: every metric screen is a toggle. Default enabled: Readout, Oil, Warm-up, Session (see [screens.md](screens.md)). Turning off the last enabled screen is refused.
- Each mount keeps its own mask, so switching mount and back restores the user's choice.

## Q-26: return to Oil in the Cluster mount

The cluster position is glanced at, and the driver expects the oil gauges there. An extra screen left on by accident hides them.

**Recommendation:** a setting `Return to Oil` with options Off, 10, 30 and 60 s, default 30 s. The timer runs only while an extra screen is shown, restarts on every press, and does nothing in Config, on the error panel or under an override. Not offered in the Dash mount, where there is no home to return to.

## Q-27: the Dash start screen

**Recommendation:** the first enabled screen in rotation order. Default Panel stays a Cluster-only row (Oil or Config). Not remembered across boots: storing the last screen on every press would wear the flash.

## Q-28: the button on a screen

The device has one button. v2 uses short press for nothing on the Oil panel and long press for Config everywhere except Config and Error.

| Option | For | Against |
|---|---|---|
| A. **Short: next screen. Long: Config. On every screen** | One rule everywhere; no `ButtonFsm` change | No room for a screen's own action (stopwatch start/stop, reset of minimum and maximum) |
| B. Short: next screen. Long: the screen's own action, else Config | Allows actions | Config unreachable from a screen with an action; inconsistent |
| C. Add a double press | More gestures | A short press must wait for a possible second press (about 300 ms), so every short press feels slower. Changes `ButtonFsm` and its tests |
| D. Add a very long press for Config (2 x long-press time) | Frees long press for actions | Long press must then fire on release, not while held: changes the v2 rule and the Wokwi scenarios |

**Recommendation: A for v2.1.** No v2.1 screen needs an action: sessions reset by themselves when the engine starts (Q-30). Decide again before a stopwatch is built (V-16).

## Q-29: engine running

Several metrics need to know when the engine runs. The board has no ignition or engine speed input, but oil pressure is a good proxy: it is near 0 bar with the engine off and well above it at idle.

**Recommendation:** running starts when pressure is at least 0.3 bar for 2 s, and ends when it is below 0.2 bar for 5 s. No valid pressure reading (sensor not ready, or implausible) counts as "not running" for the start condition and freezes the state while running. Values are constants in `lib/core` (`ENGINE_RUN_*`), to be checked on the bench (#57 to #63 do not cover this; add a bench check). Log `[T] Engine: running` and `[T] Engine: stopped`.

## Q-30: sessions

**Recommendation:**

- A session starts when the engine starts (Q-29) and ends when it stops.
- Run time counts from the start. Minimum and maximum pressure and temperature are collected while running, after a 10 s settle time (skips the start-up pressure spike and the cold-start minimum).
- When the engine stops, the last session's values stay on screen, marked as finished, until the next start resets them.
- Nothing is stored in NVS. A power cycle starts empty. (Storing per-session data would be the first NVS write that is not a user action; leave it for a later version.)

## Q-31: oil warm

**Recommendation:** a setting `Warm At` under Oil Temp., options 60, 70, 80 and 90 °C, default 80 °C. The Warm-up screen counts from the session start until the temperature reaches it. Log `[T] Warm-up: reached`.

## Q-32: pod hardware

**Recommendation:** v2.1 assumes the same board and the same 240 x 240 round GC9A01 in the pod. A 1.28 inch display is small for a dash-top pod (the Sport Chrono dial is about 60 mm). A larger round display (for example 2.1 inch, 480 x 480) means a new display driver, new draw buffer sizing (PSRAM) and every layout scaled: a separate project after v2.1. Keep all v2.1 layouts in one place per screen so they can be scaled later.

## Q-33: units

Q-03 kept the unit settings with no visible effect, waiting for a numeric readout. v2.1 adds numeric readouts.

**Recommendation:** numeric values on every screen honour Pressure Unit (bar, PSI, kPa) and Temperature Unit (C, F), through the conversions already in `core::units.h`. Gauge scales stay in bar and °C (they have no numbers on them). Q-03 is then superseded: record that in [../decisions.md](../decisions.md).

## Q-34: large digits

The largest font enabled today is Montserrat 24. A readout readable at a glance needs digits of about 48 to 64 px.

| Option | Flash | Note |
|---|---|---|
| Enable `LV_FONT_MONTSERRAT_48` | ~60 to 80 KB (full ASCII) | Simplest |
| **Generate a digits-only font with `lv_font_conv`** (`0123456789.-` plus the unit letters) | a few KB per size | One more generated asset under `src/fonts`, like the icons |

**Recommendation:** the generated font, one size (56 px) for the main value. Flash is not short (722 KB of 4.1 MB), so either is acceptable; the generated font keeps the build lean and is the only option if a 64+ px size is wanted.

## Q-35: night brightness

The pod sits in sunlight by day and in the driver's view at night, more so than the cluster.

**Recommendation:** optional, in the last phase. A `Night Brightness` setting (same options as Brightness) used while the lights line is on. Applies to both mounts.
