# Settings and persistence

```mermaid
flowchart LR
  subgraph NVS["NVS partition (partitions.csv: NVS + single factory app, no OTA)"]
    direction TB
    n1["cfg_system: default_panel str, show_splash bool"]
    n2["cfg_oil_pressur: unit str, update_rate, offset f32, scale f32, deadband"]
    n3["cfg_oil_tempera: same keys"]
    n4["cfg_button_sens: debounce_ms, long_press_ms"]
    n5["cfg_splash_pane: duration str"]
    n6["cfg_style_manag: brightness"]
    n7["cfg_meta: schema int"]
  end
  NS2["hal::NvsStore<br/>Arduino Preferences, open and close per call<br/>type must match: i32, u8, 4-byte blob, str"]
  KV["core::KeyValueStore interface<br/>Get/Put String, Int32, Bool, Float, Remove"]
  SS["core::SettingsStore<br/>Load, Save, Migrate"]
  SV["SettingsService<br/>Begin, Update, Get, Revision"]
  TEST["core::InMemoryKeyValueStore<br/>host tests only"]
  NVS --- NS2
  NS2 -. "implements" .-> KV
  TEST -. "implements" .-> KV
  KV --> SS
  SS --> SV
```

The only interface in `lib/core` is `KeyValueStore`, a real seam (NVS in firmware, memory in tests). Namespace names are cut to the 15 character NVS limit; `static_assert(FitsKeyLimit(...))` guards every namespace and key. Existing devices hold values under these exact names and types, so they must not change.

```mermaid
sequenceDiagram
  participant AP as App::Begin
  participant SV as SettingsService::Begin
  participant NV as NvsStore::Begin
  participant ER as ErrorLog
  participant ST as SettingsStore::Load
  AP->>SV: Begin()
  SV->>NV: nvs_flash_init
  Note over NV: erase partition only on NO_FREE_PAGES or NEW_VERSION_FOUND
  NV-->>SV: NvsInitResult error + erased
  alt erased
    SV->>ER: Warning Storage was erased
  end
  alt error not ESP_OK
    SV->>ER: Warning NvsUnavailable, defaults, saves fail
  end
  SV->>ST: Load(report)
  ST->>ST: Migrate: schema at least 1 else drop dead keys, record schema
  ST->>ST: per field: valid goes in, invalid gets default and is rewritten
  ST-->>SV: Settings + report migrated, rewritten, write_failed
  SV->>SV: log Invalid stored setting replaced by default when rewritten
  SV->>SV: revision_ = 1
```

**Load never fails:** the worst case is all defaults. A missing value keeps its default. A value outside `setting_options` (out of range, not in the list, unknown enum string) is replaced and rewritten. Migration 1 (Q-15, Q-16) drops the previously dead settings and removes `system.update_rate`; the schema marker is recorded only when every write succeeded.

```mermaid
flowchart TD
  U["SettingsService::Update(settings)"] --> A{"settings equal settings_ ?"}
  A -- "yes" --> R1["return true"]
  A -- "no" --> B["settings_ = settings, ++revision_"]
  B --> C["SettingsStore::Save(settings_)"]
  C --> D["SaveField per field:<br/>write only if differs from saved_<br/>(Load result or last successful save)"]
  D --> E{"schema_recorded_ ?"}
  E -- "no" --> F["PutInt32 cfg_meta schema = 1"]
  E -- "yes" --> G["skip"]
  F --> H{"all writes ok?"}
  G --> H
  H -- "yes" --> I["return true"]
  H -- "no" --> J["ReportError Warning NvsWriteFailed<br/>change stays in effect, lost on reboot<br/>failed field is retried by next Save"]
```

Writing only changed fields means a Config choice costs one NVS write instead of one per setting. The revision is bumped even when the save fails, so the new value still reaches its consumers.

| Section (menu title) | Fields (label, options) |
|---|---|
| Button | Debounce (20, 50, 100 ms); Long Press (1000, 1500, 2000, 3000 ms) |
| Display | Brightness (0 to 100 % in steps of 10) |
| Oil Press. | Pressure Unit (Bar, PSI, kPa); Update Rate (250 to 2000); Calibration Offset (-5.0 to 5.0); Calibration Scale (0.90 to 1.10); Dead-band (1, 3, 5 %) |
| Oil Temp. | Temperature Unit (C, F); Update Rate; Calibration Offset; Calibration Scale; Dead-band |
| Splash Scr. | Duration (1500, 1750, 2000, 2500 ms) |
| System | Default Panel (Oil, Config); Show Splash (toggle, true or false) |
