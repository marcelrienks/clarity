# Display and theme

```mermaid
sequenceDiagram
  participant LV as lv_timer_handler
  participant R as LVGL partial renderer
  participant CB as DisplayFlushCallback
  participant LG as LovyanGFX
  participant HW as GC9A01 over SPI2 DMA
  LV->>R: render dirty areas, 60 line strips
  R->>R: draw into buffers_[0] or buffers_[1], 240 x 60 RGB565, 28800 B each
  R->>CB: flush(display, area, data)
  CB->>CB: lv_draw_sw_rgb565_swap(data)
  CB->>LG: endWrite if no nested start, pushImageDMA(x1, y1, w, h, data)
  LG->>HW: DMA transfer, runs while LVGL draws into the other buffer
  CB->>R: lv_display_flush_ready
  LV-->>LV: return ms until next timer due
```

Two buffers allocated with `heap_caps_malloc(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`, 57,600 B in total. LVGL reads time from `millis()` through `lv_tick_set_cb` (no `lv_tick_inc`). `INVERT` (release and debug-upload) inverts panel colour for the real Waveshare module; `WOKWI_EMULATOR` sends a Memory Access Control command to mirror and swap to BGR for the simulator's ILI9341.

```mermaid
flowchart LR
  L["Lights line GPIO 33"] --> EF["EffectiveTheme<br/>Night if on, Day if off"]
  EF --> NA["Navigator ApplyTheme event<br/>every pass except while Error panel shown"]
  NA --> TA["Theme::Apply(id)<br/>no-op if same id"]
  EP["ScreenManager::Load(Error)"] --> TA
  TA --> SS["SetStyles(PaletteFor(id)) rewrites 5 shared lv_style_t"]
  SS --> RP["lv_obj_report_style_change(nullptr)<br/>refreshes every object on every screen"]
  TA --> LOG["log_t Theme applied: Day, Night or Error"]
  TA --> WID["Widgets with local colours<br/>(needle, pivot, icons, menu)<br/>restyle in panel Update when Active() changes"]
```

`Theme` holds three `Palette`s (Day, Night, Error) and the shared styles: background, text, gauge main, indicator, items and danger section. Colours a widget sets locally are read from `Colors()` when it builds or restyles.
