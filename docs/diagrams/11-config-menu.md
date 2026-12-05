# Config menu

`SETTINGS_MENU` is an `inline constexpr` table of `SettingSection` and `SettingField`. Each field binds a `Settings` member to an option list through a `CLARITY_BINDING` struct, giving it `get(index)` and `set(index)`.

```mermaid
stateDiagram-v2
  [*] --> Main: Build calls Reset, every visit starts on top
  Main --> Section: long press section row, EnteredSection
  Main --> About: long press About row, OpenedAbout
  Main --> [*]: long press Exit row, ExitConfig
  Section --> Options: long press setting row, OpenedOptions
  Section --> Section: long press toggle row, Toggle then Refresh
  Section --> Main: long press Back, ReturnedToMain
  Options --> Section: long press an option, ChooseOption writes value
  Options --> Section: long press Back, ReturnedToSection
  About --> Main: long press Back, ReturnedToMain
```

**ConfigMenu levels** (`MenuNavigator`: Main, Section, Options, plus an About flag). A short press always calls `Next()` which highlights the next row and wraps. `Rebuild()` runs on every navigation and always highlights row 0. After `ChooseOption` the menu is already back at the section menu.

```mermaid
sequenceDiagram
  participant U as User long press
  participant CP as ConfigPanel::HandleLongPress
  participant CM as core::ConfigMenu
  participant SS as SettingsService
  participant MW as MenuWheel
  U->>CP: OnButton(Long)
  CP->>CM: Activate(settings_.Get())
  CM->>CM: row kind decides, nav moves, Rebuild rows
  CM-->>CP: MenuAction kind + section + field + option
  alt ChooseOption
    CP->>CP: log Applying field setting option
    CP->>CP: Write(field, option)
    CP->>SS: Update(copy with field.set applied)
    CP->>CM: Refresh(settings)
    CP->>MW: ShowMenu: SetTitle, SetItems, SetIndex
    CP->>CP: log Returned to section menu
  else Toggle
    CP->>SS: Update via Write
    CP->>CM: Refresh
    CP->>MW: ShowMenu
  else Entered, Opened, About, Returned
    CP->>MW: ShowMenu and log the matching line
  else Exit
    CP-->>U: log Executing exit function, return ExitConfig
  end
```

The menu never writes settings: `Toggle` and `ChooseOption` only carry the field and option index. `ConfigPanel` draws, logs the `[T]` lines and writes. `ShowMenu()` copies row labels into a `std::vector`; `MenuWheel::SetItems` copies again. That is the only per-press allocation in the system.

```mermaid
flowchart LR
  subgraph rows["Rows by level"]
    direction TB
    m["Main: 6 sections, About, Exit (no Back)"]
    s["Section: Label: value rows (? if value not in list), Back"]
    o["Options: > current, two spaces for others, Back"]
    a["About: Version:, Build: (read-only Info rows), Back"]
  end
  rows --> MW["MenuWheel: 5 lv_label rows, centre row 2<br/>row i shows item (index - 2 + i + count) mod count<br/>wraps, repeats if fewer than 5 items<br/>centre 20 pt boxed, distance 1 is 14 pt, distance 2 is 12 pt<br/>colour darkened 30 % per step, floor 20 %"]
```

`MenuWheel` knows nothing of what an item does. `SetItems` keeps the index when still in range, else 0; `SetIndex` ignores out-of-range. Both redraw, so `ShowMenu()` redraws twice.
