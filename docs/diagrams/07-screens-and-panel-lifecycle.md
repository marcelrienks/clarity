# Screens and panel lifecycle

```mermaid
stateDiagram-v2
  [*] --> Splash: Begin, show_splash, no key or lock at boot
  [*] --> ScreenView: Begin, show_splash off
  [*] --> Notification: Begin, key or lock line active at boot
  Splash --> ScreenView: Finished or short press (first screen)
  ScreenView --> ScreenView: short press, next screen (Oil, Config, wrap)
  ScreenView --> ScreenActive: long press, screen has actions (Config)
  ScreenView --> ScreenView: long press, no actions (ring flash)
  ScreenActive --> ScreenView: Exit row, Deactivate
  ScreenView --> Notification: error, key or lock shows
  ScreenActive --> Notification: any notification (Deactivated, view mode)
  Notification --> Notification: next or replacing notification
  Notification --> ScreenView: dismissed, cleared or expired, none left
```

**Panel state machine.** Screens are Oil and Config (Oil, then Config last). Each is in view mode when shown; Config can be active (the menu). Notification stands for `ErrorPanel`, `KeyPanel` and `LockPanel` (error, then key present, key not present, lock). Notifications wait for the splash and take over every screen, active or not. The screen that was current returns, in view mode, when no notification is left.

```mermaid
sequenceDiagram
  participant SM as ScreenManager::Load
  participant TH as Theme
  participant N as next Panel
  participant PV as previous Panel
  participant LV as LVGL
  SM->>TH: the navigator's ApplyTheme event came first (Error for errors)
  SM->>N: screens: SetMode(mode) before Enter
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

**Swap order:** the next screen is loaded before the previous one is deleted, so the active screen is never the one being deleted. Only `Panel::Exit()` deletes LVGL objects, and only `screen_`. Panels own no `lv_timer`; time work lives in `Update(now)`. Panels never switch screens: an active screen answers a press with `Stay` or `Deactivate`, and the navigator decides everything else.

## What each panel does with a button

| Panel | Short press | Long press | Update(now) |
|---|---|---|---|
| `SplashPanel` | `Skip()` by the navigator: log `Splash: skipped`, phase = Done | ignored | Phase clock: FadeIn, Hold 500 ms, FadeOut + 200 ms pause, Done. Fade = (duration - 500) / 2 |
| `OemOilPanel` | next screen (navigator) | no actions: ring flash (navigator) | restyle on theme change, apply dead-band setting, `AnimateTo` when gauge idle |
| `KeyPanel` | dismiss (navigator) | dismiss all (navigator) | none. `SetState` logs `Key icon: green` or `red`. Hint `short: hide, long: all` |
| `LockPanel` | dismiss (navigator) | dismiss all (navigator) | none. Same hint |
| `ErrorPanel` | `RemoveSerial` the shown entry (navigator) | clear the log, dismiss all (navigator) | `ErrorView::Show` the log's `Top()`, redraws only on revision or index change. Hint `short: next, long: all` |
| `ConfigPanel` | view: next screen. Active: `ConfigMenu::Next`, move wheel | view: activate. Active: `Activate` the row; Exit answers `Deactivate` | restyle wheel on theme change |

```mermaid
stateDiagram-v2
  [*] --> FadeIn: Build starts label fade 0 to 255
  FadeIn --> Hold: elapsed at least fade_ms
  Hold --> FadeOut: elapsed at least 500 ms, fade 255 to 0
  FadeOut --> Done: elapsed at least fade_ms + 200 ms
  FadeIn --> Done: short press, Splash skipped
  Hold --> Done: short press
  FadeOut --> Done: short press
  Done --> [*]: Finished true, navigator loads the first screen
```

**SplashPanel.** The clock starts at the first `Update()` after `Enter()`. Only the label fades, not the screen, because a screen fade redraws the whole display every frame. The `test-wokwi-splash` build jumps FadeIn to Done at half the fade to prove the screen can be destroyed mid-animation.
