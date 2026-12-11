# Usage Scenarios

Walk-throughs of the device in use. The rules behind them are in [requirements.md](requirements.md); the automated versions are the Wokwi parts listed in [test.md](test.md). Pins: key present GPIO 25, key not present 26, lock 27, lights 33, button 32.

## 1. Cold start

1. Power on. The splash shows "Clarity" on the Day theme (Night if the lights are on): fade in, hold, fade out (1.5 s by default, plus a 0.2 s blank pause).
2. The Oil panel loads. The needles sweep to the current readings.
3. A short press during the splash skips it. A long press during the splash is ignored.

With Show Splash off, the Oil screen shows at once.

## 2. Lights

- Lights on: Night theme, applied in place. The panel does not reload.
- Lights off: Day theme.
- The saved theme plays no part; the signal is the car's dash lighting. Config has no theme item.

## 3. Lock and key overrides

1. Lock engaged: the Lock panel (red icon) covers the Oil screen, with the hint `short: hide, long: all`.
2. Key not present: the Key panel with a red icon replaces the Lock panel.
3. Key present: the Key panel recolours to green. If both lines are active, present wins.
4. Lock released: nothing changes while a key line is still active.
5. Key line released: the Oil screen returns 2 s later, without splash.
6. A short press on the Key or Lock panel hides it while its line stays on (`short: hide`); it comes back when the line goes off and on, or when the key state changes. A long press hides every notification (`long: all`).

Key and lock lines count as on until they have been off for 2 s, so a blinking lamp keeps its panel steady and every key or lock change that clears a line shows 2 s after the line drops. Key present to not present keeps the green icon for those 2 s (present wins while both read on). The lights line follows at once.

If key or lock is already active at power-on, that panel shows directly, with no splash and no Oil screen.

## 4. Errors

1. An error or warning is reported (for example an open sender, a failed save, or the debug button). Once the splash is done, the Error panel takes over, with the Error theme. It shows `errors: N`, the level (`CRIT`, `ERR` or `WARN`), the source, the message and the hint `short: next, long: all`, most severe first.
2. Short press: remove the current error, a critical one too, and show the next. After the last one the previous panel returns.
3. Long press: dismiss all notifications: the error log is cleared and an active key or lock is hidden too (v2 showed the key or lock panel next). The current screen shows.
4. An error removes itself from the log once it has been shown: a warning after 3 s, an error after 5 s. A critical error stays until a press. When the last one goes, the previous panel returns.
5. On restore, the next notification that is still active and not hidden shows (key, then lock), otherwise the current screen, and the theme follows the lights line. A press that was in progress when a notification showed, was replaced or cleared is cancelled (`Button: cancelled`): release and press again.

## 5. Configuration

1. On the Oil screen, short press: Config is the next screen (the last one; another short press wraps to Oil). It shows in view mode. Hold the button until the long-press time passes: Config becomes active and shows its main menu: Button, Display, Oil Press., Oil Temp., Splash Scr., System, About, Exit. A long press on Oil does nothing but report that it has no actions.
2. Short press moves down the menu; long press opens a section.
3. In a section, short press moves between fields and Back. Long press on a field opens its option list (`>` marks the current value), or flips it when it is a toggle.
4. Each section row reads `Label: value`. Long press on an option saves it, applies it at once and returns to the section menu: brightness changes the backlight, the long-press time applies to the next press, a sample rate or dead-band changes the gauges.
5. Back from an option list returns to the section; Back from a section returns to the main menu.
6. Exit returns Config to view mode. A key, lock or error notification that arrives during the menu closes it (every choice was already saved) and, when it is gone, the Config screen returns in view mode, not the menu.

## 6. Failed start

If the display fails to start (`F01`), the device restarts after 10 s; the screen is still blank then, because there is no display to draw on. After 3 failed starts in a row it stops restarting until power is cycled. The same happens after 3 panic or watchdog resets in a row before the device has run for 30 s: the screen then shows `System fault` over `F03` in red on black. A crash after 30 s of running does not count, and 30 s of running clears the count.

## 7. Unexpected reset

After a panic or watchdog reset, a warning (source `Reset`, message such as `panic (1 since power-on)`) shows on the Error panel at the next start. A software restart or brownout shows nothing.
