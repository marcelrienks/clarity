# Behavioural Specification

What the device does. The Wokwi scenarios in `test/wokwi/` check the parts marked (W). Design is in [architecture.md](architecture.md), settings in [config.md](config.md), wiring in [hardware.md](hardware.md).

## Boot

1. Display (GC9A01, 240x240, SPI) and LVGL start. A failure shows `System fault F<code>` and restarts after 10 s; after 3 consecutive failed starts the device stays on that screen (W, part 8). A panic or watchdog reset before 30 s of uptime also counts as a failed start (`F03` at the third); a crash after 30 s does not.
2. Settings load from NVS. Missing values take defaults; an invalid stored value is replaced by its default.
3. The theme starts on Day. Inputs are read once.
4. If key or lock is active, that panel shows at once, with no splash and no default panel. Otherwise the default panel shows (default Oil), behind the splash when Show Splash is on (default on).
5. Splash: the "Clarity" label fades in, holds 500 ms, fades out, then the target loads. Total time is the Splash Duration setting (1500 default); each fade lasts (duration - 500) / 2 ms.
6. After an unexpected reset (panic or watchdog) a warning is queued and shows on the error panel.

## Display priority

| Priority | Source | Shows |
|---|---|---|
| 1 | Any error entry, including a warning | Error panel, Error theme |
| 2 | Key present (GPIO 25) or key not present (GPIO 26) | Key panel: green icon when present, red when not. Present wins if both are active. |
| 3 | Lock (GPIO 27) | Lock panel, red icon |
| style | Lights (GPIO 33) | Night theme on, Day theme off. Never changes the panel. |
| base | User panel | The default panel |

- A higher override hides lower ones; their state is tracked.
- When an override clears, the next one shows. With none left, the user panel shows again, without splash.
- A change between key present and not present recolours the key panel.
- Overrides wait for the splash to finish. Config is modal: an override during Config returns to the user panel, not to Config.
- Debug builds: GPIO 34 reports one warning, one error and one critical error.

## Panels and buttons

| Panel | Content | Short press | Long press |
|---|---|---|---|
| Splash | "Clarity" fade | Skip to the target panel | Open Config |
| Oil | Pressure gauge (left, 0 to 6.0 bar, danger at 0.5 bar and below) and temperature gauge (right, 0 to 120 °C, danger at 100 °C and above), 750 ms needle animation, per-sensor dead-band, danger colouring of needle and icon (always red in Night) | None | Open Config |
| Key | Key icon | None | Open Config |
| Lock | Lock icon | None | Open Config |
| Error | Errors by severity, border coloured by level, "n/m" counter, new errors appear live | View the current error and show the next; the last one clears the log and restores. A critical error is marked acknowledged and stays listed until cleared. | Clear all errors and restore |
| Config | Section menu, then option lists | Next item | Select (enter, toggle, set value, Back, Exit) |

Buttons and overrides act in the pass they arrive, also while a gauge animates.

## Button

- GPIO 32, active high, pull-down.
- Contact debounce from settings: 20, 50 (default) or 100 ms.
- Short press: released after at least 50 ms and before the long-press time.
- Long press: fires once, while the button is still held, at the long-press time (default 1500 ms; 1000, 1500, 2000 or 3000).
- No maximum press time.

## Config

- Main menu: Button, Display, Oil Press., Oil Temp., Splash Scr., System, About, Exit. A section opens its menu of fields plus Back; a field opens its option list with `>` on the current value, or flips in place when it is a toggle.
- Back from an option list goes to its section menu; Back from a section goes to the main menu. Exit returns to the user panel. About is read-only (Version, Build).
- A chosen value is saved to NVS and applied at once.
- Brightness, debounce, long-press time, sample rate, offset, scale and dead-band all take effect. The pressure and temperature unit settings do not (no numeric readout, Q-03).
- Details: [config.md](config.md).

## Sensing

- Oil pressure (GPIO 36) and oil temperature (GPIO 39) are sampled at their own rates (250, 500, 1000 or 2000 ms), averaged over the window, filtered, converted with the sender's characteristic and calibrated in bar and °C.
- A reading outside the plausible millivolt range (open or shorted sender) raises one warning per episode and the gauge holds its last good value.
- Gauge scales clamp: 0 to 6.0 bar (Q-01) and 0 to 120 °C.

## Errors

- At most 10 entries. When full, the least important entry (lowest severity, then oldest) is dropped.
- Warnings expire after 10 s.
- Each entry has a level, a source, a message of up to 127 characters, a timestamp and an acknowledged flag.

## Themes

Day, Night and Error. Lights on gives Night, lights off gives Day, the error panel forces Error. The theme is not a setting (Q-05). The Config panel draws its background dark red in Night.

## Builds

| Env | Purpose | Flags |
|---|---|---|
| `release` | Hardware | `INVERT`, no logs |
| `debug-upload` | Hardware debug | `INVERT`, `CLARITY_DEBUG`, log level 3 |
| `debug-local` | Simulator, verbose | `WOKWI_EMULATOR`, `CLARITY_DEBUG`, `TEST_LOGS`, log level 5 |
| `test-wokwi` | Simulator, automated | `WOKWI_EMULATOR`, `CLARITY_DEBUG`, `TEST_LOGS`, log level 0 |
| `test-wokwi-release`, `-splash`, `-failinit` | Simulator, one defect path each | see [test.md](test.md) |

## Test contract

The scenarios wait for `[T]` serial lines. Their text is defined once in `include/utilities/test_events.h`; see [architecture.md](architecture.md#logging-and-the-test-contract).
