# Behavioural Specification

What the device does. The Wokwi scenarios in `test/wokwi/` check the parts marked (W). Design is in [architecture.md](architecture.md), settings in [config.md](config.md), wiring in [hardware.md](hardware.md).

## Boot

1. Display (GC9A01, 240x240, SPI) and LVGL start. A failed start restarts the device after 10 s; after 3 consecutive failed starts it stays put (W, part 8). Fault codes: `F01` display init failed, `F02` forced init failure (`test-wokwi-failinit` only), `F03` crash loop. A panic or watchdog reset before 30 s of uptime also counts as a failed start (`F03` at the third); a crash after 30 s does not, and 30 s of uptime clears the count. Only `F03` is drawn (`System fault` over `F03`, red on black): `F01` and `F02` occur before the display has a screen, so the display stays blank. A power cycle resets the count.
2. Settings load from NVS. Missing values take defaults; an invalid stored value is replaced by its default.
3. The theme starts on Day; if the lights line is on, Night is applied before the first panel. Inputs are read once.
4. If key or lock is active, that panel shows at once, with no splash and no default panel. Otherwise the default panel shows (default Oil), behind the splash when Show Splash is on (default on).
5. Splash: the "Clarity" label fades in, holds 500 ms, fades out, then the target loads. Each fade lasts (duration - 500) / 2 ms, and a 200 ms blank pause follows the fade-out, so the splash lasts the Splash Duration setting (1500 default) plus 200 ms.
6. After an unexpected reset (panic or watchdog) a warning is queued and shows on the error panel: source `Reset`, message `<reason> (N since power-on)`, reason one of `panic`, `interrupt watchdog`, `task watchdog`, `other watchdog`. A software restart, brownout or external reset queues nothing.

## Display priority

| Priority | Source | Shows |
|---|---|---|
| 1 | Any error entry, including a warning | Error panel, Error theme (waits for the splash) |
| 2 | Key present (GPIO 25) or key not present (GPIO 26) | Key panel: green icon when present, red when not (Day and Night). Present wins if both are active. |
| 3 | Lock (GPIO 27) | Lock panel, red icon |
| style | Lights (GPIO 33) | Night theme on, Day theme off. Never changes the panel. |
| base | User panel | The default panel |

- A higher override hides lower ones; their state is tracked.
- When an override clears, the next one shows. With none left, the user panel shows again, without splash. A key or lock override clears 2 s after its line goes off (the line hold, see Button).
- A change between key present and not present recolours the key panel.
- Overrides wait for the splash to finish. Config is modal: an override during Config returns to the user panel, not to Config.
- Debug builds: GPIO 34 reports one warning, one error and one critical error. `test-wokwi-release` reports one error per press instead.

## Panels and buttons

| Panel | Content | Short press | Long press |
|---|---|---|---|
| Splash | "Clarity" fade | Skip to the target panel | Open Config |
| Oil | Pressure gauge (left, 0 to 6.0 bar, danger at 0.5 bar and below) and temperature gauge (right, 0 to 120 °C, danger at 100 °C and above), 750 ms needle animation, per-sensor dead-band, danger colouring of needle and icon (the icon is always red in Night) | None | Open Config |
| Key | Key icon | None | Open Config |
| Lock | Lock icon, always red | None | Open Config |
| Error | One error at a time, most severe first (oldest first among equals): count `errors: N` on top, level `CRIT`, `ERR` or `WARN` (border and level text red, yellow, white), source, message, and the hint `short: next, long: exit`; new errors appear live | Remove the current error (a critical one too) and show the next; removing the last one restores. | Clear all errors and restore (the hint says "exit") |
| Config | Five rows of a menu wheel with the title on top and the hint `Short: Next \| Long: Select` below | Next item (wraps) | Select (enter, toggle, set value, Back, Exit) |

Buttons and overrides act in the pass they arrive, also while a gauge animates.

## Button

- GPIO 32, active high, pull-down.
- Contact debounce from settings: 20, 50 (default) or 100 ms. The key, lock and lights lines use a fixed 30 ms debounce. The key present, key not present and lock lines are then held: each counts as on from its first debounced rise until it has been off for 2 s (`LINE_OFF_HOLD_MS`, Q-50), so a blinking lamp reads as one steady on. The lights line is not held. The long-press time applies to a press already in progress.
- Short press: released after at least 50 ms and before the long-press time.
- Long press: fires once, while the button is still held, at the long-press time (default 1500 ms; 1000, 1500, 2000 or 3000).
- No maximum press time.

## Config

- Main menu (title `Configuration`): Button, Display, Oil Press., Oil Temp., Splash Scr., System, About, Exit. A section opens its menu of `Label: value` rows plus Back; a field opens its option list (titled with the field label) with `> ` on the current value, or flips in place when it is a toggle. Every menu starts with its first row highlighted.
- Back from an option list goes to its section menu; Back from a section goes to the main menu. Exit returns to the user panel. About is read-only (`Version: <git describe>`, `Build: release`, `debug` or `wokwi`) and ends with Back.
- A chosen value is saved to NVS and applied at once.
- Config opens with a long press on the Splash, Oil, Key or Lock panel (also as the default panel, if chosen).
- Brightness, debounce, long-press time, sample rate, offset, scale and dead-band all take effect. The pressure and temperature unit settings do not (no numeric readout, Q-03).
- Details: [config.md](config.md).

## Sensing

- Oil pressure (GPIO 36) and oil temperature (GPIO 39) are sampled at their own rates (250, 500, 1000 or 2000 ms), averaged over the window, converted with the sender's characteristic, calibrated in bar and °C, then smoothed by a filter.
- Each window mean goes through a first-order filter (alpha 0.25, seeded by the first window).
- A window mean outside the plausible range at the pin (pressure 150 to 3050 mV, temperature 20 to 3050 mV; open or shorted sender) raises one warning per episode and the gauge holds its last good value. Source `Pressure sensor` or `Temperature sensor`, message `Open or shorted sender (N mV)`.
- The first reading sweeps the needle in from the scale minimum.
- Gauge scales clamp: 0 to 6.0 bar (Q-01) and 0 to 120 °C.

## Errors

- At most 10 entries. When full, the least important entry (lowest severity, then oldest) is dropped; a new entry that ranks below every stored one is rejected.
- An entry expires from the moment it first shows: a warning after 3 s, an error after 5 s. A critical entry never expires and leaves on a press or a clear (Q-56, Q-57). An entry that has not shown yet waits.
- Each entry has a level, a fault code, a source, a message of up to 127 characters, a timestamp and a serial that tells entries apart.
- When the last entry expires while the error panel is open, the panel closes and the previous panel returns.
- Reporters (level, source, message):

| Level | Source | Message |
|---|---|---|
| Warning | Pressure sensor / Temperature sensor | Open or shorted sender (N mV) |
| Warning | Settings | Saving settings failed - changes are lost on reboot |
| Warning | Settings | Storage was erased - settings reset to defaults |
| Warning | Settings | Storage unavailable - using default settings, changes are not saved |
| Warning | Reset | `<reason> (N since power-on)` |
| Critical | App | DisplayDriver initialization failed (logged only; the panel never shows, the device is on the fault path) |
| Warning, Error, Critical | DebugTest | Test warning, error, critical error from debug error trigger @`<ms>` (`CLARITY_DEBUG` only) |
| Error | TestInject | Injected test error (`test-wokwi-release` only) |

## Themes

Day, Night and Error. Lights on gives Night, lights off gives Day, the error panel forces Error. The theme is not a setting (Q-05).

| Theme | Look |
|---|---|
| Day | Background `#121212`, light grey text and ticks, red danger zone, visible pivot |
| Night | Black background, red `#B00020` text, ticks and icons, white needle (red `#DC143C` in danger), hidden pivot, Config background dark red `#1A0000` |
| Error | Black background, white text; level colours critical red `#FF0000`, error yellow `#FFFF00`, warning white |

## Builds

| Env | Purpose | Flags |
|---|---|---|
| `release` | Hardware | `INVERT` (inverted display colours), no logs |
| `debug-upload` | Hardware debug | `INVERT`, `CLARITY_DEBUG`, log level 3 |
| `debug-local` | Simulator, verbose | `WOKWI_EMULATOR`, `CLARITY_DEBUG`, `TEST_LOGS`, log level 5 |
| `test-wokwi` | Simulator, automated | `WOKWI_EMULATOR`, `CLARITY_DEBUG`, `TEST_LOGS`, log level 0 |
| `test-wokwi-release`, `-splash`, `-failinit` | Simulator, one defect path each | see [test.md](test.md) |

## Test contract

The scenarios wait for `[T]` serial lines. Their text is defined once in `include/utilities/test_events.h`; see [architecture.md](architecture.md#logging-and-the-test-contract).
