# Screens and panel lifecycle

```mermaid
stateDiagram-v2
  [*] --> Splash: Begin, show_splash, no key or lock at boot
  [*] --> UserPanel: Begin, show_splash off
  [*] --> KeyOrLock: Begin, key or lock line active at boot
  Splash --> UserPanel: Finished, splash_target_
  Splash --> Config: long press
  UserPanel --> Config: long press, OpenConfig
  KeyOrLock --> Config: long press
  Config --> UserPanel: Exit row, ExitConfig
  UserPanel --> KeyOrLock: key or lock line, after splash
  KeyOrLock --> KeyOrLock: key state change, recolour in place
  KeyOrLock --> UserPanel: lines cleared, restoration
  UserPanel --> Error: any ErrorLog entry, after splash
  KeyOrLock --> Error: any entry
  Config --> Error: any entry
  Error --> UserPanel: ClearErrors, no override active
  Error --> KeyOrLock: ClearErrors, override still active
  state UserPanel {
    [*] --> Oil: default_panel Oil
    [*] --> ConfigAsUser: default_panel Config
  }
```

**Panel state machine.** UserPanel is `Oil` or `Config` per the Default Panel setting. KeyOrLock stands for `KeyPanel` and `LockPanel` (priority key present, key not present, lock). Overrides wait for the splash. While Error is shown, line changes are remembered and acted on at restoration.

```mermaid
sequenceDiagram
  participant SM as ScreenManager::Load
  participant TH as Theme
  participant N as next Panel
  participant PV as previous Panel
  participant LV as LVGL
  SM->>TH: if panel is Error: Apply(ThemeId::Error)
  alt next is the active panel
    SM->>N: Key only: SetState(key) recolours in place
    SM->>SM: log Panel loaded
  else a different panel
    SM->>SM: previous = exchange(active_, next)
    SM->>N: Key only: SetState(key) before Enter
    SM->>N: Enter(theme)
    N->>LV: lv_obj_create, ApplyBackground, Build, lv_screen_load
    SM->>SM: log Panel loaded
    SM->>PV: Exit()
    PV->>PV: OnExit clears theme pointer and widgets
    PV->>LV: lv_obj_delete(screen) removes children and animations
  end
```

**Swap order:** the next screen is loaded before the previous one is deleted, so the active screen is never the one being deleted. Only `Panel::Exit()` deletes LVGL objects, and only `screen_`. Panels own no `lv_timer`; time work lives in `Update(now)`. Panels never switch screens: they return a `NavIntent`.

## What each panel does with a button

| Panel | Short press | Long press | Update(now) |
|---|---|---|---|
| `SplashPanel` | log `Splash: skipped`, phase = Done | `OpenConfig` | Phase clock: FadeIn, Hold 500 ms, FadeOut + 200 ms pause, Done. Fade = (duration - 500) / 2 |
| `OemOilPanel` | nothing | `OpenConfig` | restyle on theme change, apply dead-band setting, `AnimateTo` when gauge idle |
| `KeyPanel` | nothing | `OpenConfig` | none. `SetState` logs `Key icon: green` or `red` |
| `LockPanel` | nothing | `OpenConfig` | none |
| `ErrorPanel` | `RemoveSerial` the shown entry; `ClearErrors` when none left | `Clear()` then `ClearErrors` | `ErrorView::Show`, redraws only on revision or index change |
| `ConfigPanel` | `ConfigMenu::Next`, move wheel | `Activate` the row; `ExitConfig` on Exit | restyle wheel on theme change |

```mermaid
stateDiagram-v2
  [*] --> FadeIn: Build starts label fade 0 to 255
  FadeIn --> Hold: elapsed at least fade_ms
  Hold --> FadeOut: elapsed at least 500 ms, fade 255 to 0
  FadeOut --> Done: elapsed at least fade_ms + 200 ms
  FadeIn --> Done: short press, Splash skipped
  Hold --> Done: short press
  FadeOut --> Done: short press
  Done --> [*]: Finished true, navigator loads splash_target_
```

**SplashPanel.** The clock starts at the first `Update()` after `Enter()`. Only the label fades, not the screen, because a screen fade redraws the whole display every frame. The `test-wokwi-splash` build jumps FadeIn to Done at half the fade to prove the screen can be destroyed mid-animation.
