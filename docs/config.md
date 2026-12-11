# Configuration

User settings, edited on the Config panel and stored in NVS. The menu is the static table `SETTINGS_MENU` in `lib/core/include/clarity/core/settings_menu.h`; the allowed values are in `settings.h` (`setting_options`). If this page and those files disagree, the files win.

## Menu

Config is the last screen: a short press on Oil goes to it, a long press activates it and opens the main menu. In the menu a short press moves to the next row and a long press selects. Every chosen value is saved and applied at once, and the menu returns to the section menu (first row highlighted). Short press wraps from the last row to the first.

| Section | Field | Options | Default | Effect |
|---|---|---|---|---|
| Button | Debounce (ms) | 20, 50, 100 | 50 | Contact debounce of the button |
| | Long Press (ms) | 1000, 1500, 2000, 3000 | 1500 | Hold time that counts as a long press |
| Display | Brightness | 0% to 100% in steps of 10 | 100% | Backlight PWM; 100% is PWM 100 of 255, the level the device always ran at; 0% turns the backlight off |
| Oil Press. | Pressure Unit | Bar, PSI, kPa | Bar | **None** (see below) |
| | Update Rate (ms) | 250, 500, 1000, 2000 | 500 | Sample window of the pressure sensor |
| | Calibration Offset | -5.0, -2.0, -1.0, -0.5, 0.0, 0.5, 1.0, 2.0, 5.0 | 0.0 | Added to the reading, in bar |
| | Calibration Scale | 0.90, 0.95, 1.00, 1.05, 1.10 | 1.00 | Multiplies the reading |
| | Dead-band (%) | 1, 3, 5 | 3 | Smallest change that moves the needle |
| Oil Temp. | Temperature Unit | C, F | C | **None** (see below) |
| | Update Rate (ms) | 250, 500, 1000, 2000 | 500 | Sample window of the temperature sensor |
| | Calibration Offset | as pressure | 0.0 | Added to the reading, in °C |
| | Calibration Scale | as pressure | 1.00 | Multiplies the reading |
| | Dead-band (%) | 1, 3, 5 | 3 | Smallest change that moves the needle |
| Splash Scr. | Duration | 1500ms, 1750ms, 2000ms, 2500ms | 1500ms | Splash time: fade in, 500 ms hold, fade out, plus a 200 ms blank pause |
| System | Default Panel | Oil, Config | Oil | No effect since v2.1: the device always starts on the first screen (Oil). The row goes in V-04 |
| | Show Splash | true, false (toggles in place) | true | Splash at boot |

The main menu (title `Configuration`) lists the sections in this order, then About and Exit. Section menus show rows as `Label: value`; option lists are titled with the field label and mark the current value with `> ` (others are indented). About (title `About`) shows `Version: <git describe>` and `Build: release`, `debug` or `wokwi` (read-only). Show Splash lists `true` then `false`. The menu wheel shows five rows with the hint `Short: Next | Long: Select`. Each section menu, option list and About ends with Back. Back from an option list goes to its section menu; Back from a section goes to the main menu.

Offset and scale apply to the reading in engineering units (bar, °C) as `value * scale + offset`, before the gauge scale clamps it. Dead-band is a percentage of the gauge range, at least one gauge unit (0.1 bar, 1 °C): 1/3/5 % is 0.1/0.1/0.3 bar on the pressure gauge and 1/3/6 °C on the temperature gauge; a change smaller than that leaves the needle alone. The sample rate is the averaging window of the sensor; each window mean is then smoothed (alpha 0.25).

### The unit settings have no visible effect

The oil panel shows needles only, with no numeric readout (Q-03). The sensors read in bar and °C and ignore the Pressure Unit and Temperature Unit settings. They are stored and validated so a future readout can use them (`core::units.h` already has the conversions). Changing them changes nothing on screen.

## Storage

Settings live in NVS. A namespace is `cfg_` plus the section name, cut to 15 characters. Existing devices hold values under these exact names and types, so they must not change.

| Namespace | Keys (type) |
|---|---|
| `cfg_system` | `default_panel` (string: `OemOilPanel` or `ConfigPanel`), `show_splash` (bool) |
| `cfg_style_manag` | `brightness` (int) |
| `cfg_oil_pressur` | `unit` (string), `update_rate` (int), `offset` (float), `scale` (float), `deadband` (int) |
| `cfg_oil_tempera` | `unit` (string), `update_rate` (int), `offset` (float), `scale` (float), `deadband` (int) |
| `cfg_button_sens` | `debounce_ms` (int), `long_press_ms` (int) |
| `cfg_splash_pane` | `duration` (string, for example `"1500"`) |
| `cfg_meta` | `schema` (int, currently 1) |

- A missing key keeps its default. A stored value that is not one of the allowed options is replaced by the default on load (`[T] Invalid stored setting replaced by default`). A stored default panel that is no longer allowed (for example `DiagnosticPanel`) falls back to Oil.
- The old `system.update_rate` and a stored `theme` are no longer read. The theme follows the lights signal (Q-05).
- Migration 1 (Q-15, Q-16) removes the stored values of the settings that never took effect before (sensor rate, offset, scale and dead-band, debounce, brightness, `system.update_rate`) once, so they start at their defaults. It runs again on the next boot if a write failed.
- A failed NVS write reports a "Settings" warning (`Saving settings failed - changes are lost on reboot`) to the error panel. An NVS erase at boot reports `Storage was erased - settings reset to defaults`; an NVS that cannot start reports `Storage unavailable - using default settings, changes are not saved`.
- Only changed values are written on each save.

### Legacy layout (firmware before v2)

Devices that ran the old firmware hold these keys. v2 reads the ones it still uses and migration 1 clears the rest. This table is the reference for the real-dump fixture in issue #57. It was written from the old code, not from a device dump, so check it against a real dump.

| Namespace | Legacy key (type, default) | v2 |
|---|---|---|
| `cfg_system` | `default_panel` (string, `OemOilPanel`; options included the nonexistent `DiagnosticPanel`) | read; an unlisted value falls back to the default |
| | `update_rate` (int, 500) | no longer read (Q-16); cleared by migration 1 |
| | `show_splash` (bool, true) | read |
| `cfg_style_manag` | `theme` (string) | ignored (Q-05) |
| | `brightness` (int, 80) | cleared by migration 1; default is now 100 |
| `cfg_oil_pressur` | `unit` (string, `Bar`) | read |
| | `update_rate` (int, 500), `offset` (float, 0.0), `scale` (float, 1.0) | cleared by migration 1 |
| | `oil_pressure_component.deadband_percent` (int, 3) | cleared; the old key was 39 characters, so saving it failed |
| `cfg_oil_tempera` | `unit` (string, `C`) | read |
| | `update_rate`, `offset`, `scale`, dead-band | cleared by migration 1 |
| `cfg_button_sens` | `debounce_ms` (int, 400; options 200, 400, 600) | cleared by migration 1; new options are 20, 50, 100 (Q-04) |
| | `long_press_ms` (int, 1500) | read |
| `cfg_splash_pane` | `duration` (string, `"1500"`) | read |

## Adding a setting

1. Add the field to `Settings` (`settings.h`) with its default and an option list in `setting_options`; include it in `operator==`.
2. Add a binding, a field entry and a label list in `settings_menu.h`.
3. Add its key to `settings_keys` and to `SettingsStore` load and save. Keep the key within 15 characters.
4. Pass the value to its consumer in `App::ApplySettings()` or the panel's `ApplySettings()`.
5. Add native tests (`test_settings_store`, `test_settings_menu`) and update this page.
