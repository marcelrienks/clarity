# Usage Scenarios

Walk-throughs of the device in use. The rules behind them are in [requirements.md](requirements.md); the automated versions are the Wokwi parts listed in [test.md](test.md). Pins: key present GPIO 25, key not present 26, lock 27, lights 33, button 32.

## 1. Cold start

1. Power on. The splash shows "Clarity" on the Day theme: fade in, hold, fade out (1.5 s by default).
2. The Oil panel loads. The needles sweep to the current readings.
3. A short press during the splash skips it. A long press during the splash opens Config.

With Show Splash off, the default panel shows at once.

## 2. Lights

- Lights on: Night theme, applied in place. The panel does not reload.
- Lights off: Day theme.
- The saved theme plays no part; the signal is the car's dash lighting. Config has no theme item.

## 3. Lock and key overrides

1. Lock engaged: the Lock panel (red icon) replaces the Oil panel.
2. Key not present: the Key panel with a red icon replaces the Lock panel.
3. Key present: the Key panel recolours to green. If both lines are active, present wins.
4. Lock released: nothing changes while a key line is still active.
5. Key line released: the Oil panel returns, without splash.

If key or lock is already active at power-on, that panel shows directly, with no splash and no Oil panel.

## 4. Errors

1. An error or warning is reported (for example an open sender, a failed save, or the debug button). Once the splash is done, the Error panel takes over, with the Error theme.
2. Short press: view the current error and show the next. After the last one, the log clears and the previous panel returns. A critical error is marked acknowledged and stays listed until cleared.
3. Long press: clear all errors and restore.
4. A warning removes itself after 10 s.
5. On restore, the highest active override shows (key, then lock), otherwise the Oil panel, and the theme follows the lights line.

## 5. Configuration

1. On the Oil panel (or Key, Lock, Splash), hold the button until the long-press time passes. Config opens on its main menu: Button, Display, Oil Press., Oil Temp., Splash Scr., System, About, Exit.
2. Short press moves down the menu; long press opens a section.
3. In a section, short press moves between fields and Back. Long press on a field opens its option list (`>` marks the current value), or flips it when it is a toggle.
4. Long press on an option saves it and applies it at once: brightness changes the backlight, the long-press time applies to the next press, a sample rate or dead-band changes the gauges.
5. Back from an option list returns to the section; Back from a section returns to the main menu.
6. Exit returns to the user panel. A key, lock or error override that arrives during Config also returns to the user panel afterwards, not to Config.

## 6. Failed start

If the display or another required step fails at boot, the screen shows `System fault F01` (display) and the device restarts after 10 s. After 3 failed starts in a row it stays on the fault screen until power is cycled. The same happens after 3 panic or watchdog resets in a row before the device has run for 30 s (`F03`); a crash after 30 s of running does not count.

## 7. Unexpected reset

After a panic or watchdog reset, a warning ("Reset", with the reason) shows on the Error panel at the next start.
