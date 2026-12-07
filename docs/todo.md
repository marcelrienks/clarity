# Todo: main vs v2 review follow-ups

Source: a comparison of `main` (the original working version) and `v2` (the re-architecture), and a bloat and performance review of `v2`, done 2026-12-07 on commit `5463069`. Each finding says how it was checked. "Not measured" means no hardware or profiler run was made.

Item IDs here are `R-nn`. A behaviour change needs a `Q-` decision in [decisions.md](decisions.md) first (see CLAUDE.md).

## 1. Results

### 1.1 Size and structure, main vs v2

Both built with `pio run -e release -t size` from `git archive` copies (the working tree was not touched). Same toolchain for both: `espressif32` 8.0.0, LVGL 9.3.0, LovyanGFX 1.2.7. `main` does not build as committed: its floating library ranges resolve to LVGL 9.6.0, which fails to compile (see the "Library compatibility" table in `decisions.md`). The `main` copy was therefore built with the pins and the two flag changes from Q-11 (add `-D LV_KCONFIG_IGNORE`, remove the two `ARDUINO_USB_*` flags), plus ArduinoJson pinned to 7.3.1. The `LV_USE_FS_FATFS` flag in `main` was replaced by `LV_KCONFIG_IGNORE` in that copy. That flag has no use in the project code, but it was not checked separately.

| | main | v2 | change |
|---|---|---|---|
| text | 843,115 B | 468,483 B | -44% |
| data | 539,428 B | 253,504 B | -53% |
| bss | 16,609 B | 10,993 B | -34% |
| text+data+bss | 1,399,152 B | 732,980 B | **-47.6%** |
| Project code (`.cpp`+`.h`, no icons) | ~16.5k lines | ~12.3k lines | -25% |
| Host unit tests | 0 | 17 suites, 316 cases, all pass (ASan+UBSan) | |
| Wokwi scenarios | 1 | 9 parts | |
| CI | none | lint, cppcheck, clang-tidy, build, Wokwi | |
| `Instance()` singleton references | 146 | 0 | |
| `new`/`make_unique`/`std::string`/`String` hits | 356 | 33 | |

The build time for `release` was 47 s for main and 34 s for v2 (cold, same machine).

### 1.2 What v2 gets right (no action)

- Layers: `lib/core` (no platform headers) / `src/hal` / `src/ui` + `src/panels`, enforced by `tools/check_layering.sh` in CI.
- No singletons. One `App` is built in `setup()` and owns its dependencies.
- Pinned platform and libraries, `-Wall -Wextra -Wshadow ...` on project sources only, cppcheck and clang-tidy in CI, formatting check.
- Crash handling: loop watchdog plus `BootGuard` in RTC memory.
- Static `constexpr` menu table instead of run-time registration (Q-14).
- Draw buffers are two DMA-capable internal buffers in partial render mode, SPI at 80 MHz.

### 1.3 Bloat and extras, checked item by item

| Item | Finding | Verdict |
|---|---|---|
| `docs/restructure.md` | 1,195 lines, 36% of all docs (3,324 lines). A finished plan; its decisions are already in `decisions.md`. | Removed, see R-08. |
| `docs/diagrams/` (was 15 files, now 9, see R-09) | Heavy overlap with `architecture.md`. They needed a two-pass audit to match the code and will drift again. | Trim to the diagrams that show something the code does not. |
| `Navigator` (342 lines) vs `MenuNavigator` (95 lines) | Different jobs: `Navigator` decides panel transitions, overrides and theme events and returns a `NavStep`; `MenuNavigator` tracks menu level, section and item. | **Not a duplicate. Do not merge.** |
| `CLARITY_BINDING` macro, `settings_menu.h` | 15 macro-generated `struct`s that bind a settings member to its option list. Works, but it is the only macro-generated type code in `lib/core`. | Low value, see R-07. |
| `test_inject`, `test_events`, `CLARITY_TEST_*` flags | 11 `#ifdef` sites, 4 extra Wokwi envs. Compiled out of `release`. Buys the only UI-layer test coverage. | Keep. Cost is the Wokwi quota, not binary size. |
| `std::string` in `App::ReportDebugErrors` (`app.cpp`) | Inside `#ifdef CLARITY_DEBUG`, runs only on the debug error button. | Not a release or hot-path cost. No action. |
| `KeyValueStore` virtual interface | One real implementation (`NvsStore`) plus an in-memory fake used by tests. | Justified by the tests. Keep. |
| `LV_USE_OBSERVER` | Enabled in `lv_conf.h`; no `lv_subject`/`lv_observer` use in `src` or `include`, and no such symbol in the linked ELF (the linker drops it). | Config noise only, no flash gain, see R-05. |
| Fonts | 8 Montserrat sizes enabled and all 8 are referenced. Font data is about 122 KB of the 722 KB image (glyph bitmaps, kerning, cmaps). The largest bitmap is 23.9 KB. | Not worth trimming. Flash is not the constraint (see below). |
| Icons | `key_solid` 22.5 KB, `lock_alt_solid` 19.6 KB, the two oil icons ~1 KB each. Already `LV_COLOR_FORMAT_A8`, recoloured at run time. | Could halve with A4, saving ~20 KB. Not worth it. |
| `lv_theme_default` | Linked in (~3.7 KB). The project has its own `Theme`. | Unverified whether it can be turned off, see R-06. |

Flash headroom: the app partition is 4,128,768 B (Q-13), the `release` image is about 722 KB. Size optimisation has no practical value for now.

### 1.4 Performance review

Nothing below was measured on hardware.

- Loop: one `lv_timer_handler()` per pass, then `delay()` clamped to 1 to 10 ms. Fine for a 30 fps gauge.
- Sensors: every pass calls `OilSensors::Update` for both channels (Q-21). This is by design, since each channel averages samples over its `sample_ms` window and then applies an IIR filter. Each pass is one `analogReadMilliVolts` per channel. The CPU cost is unknown.
- Heap: LVGL uses the C library `malloc` (`LV_STDLIB_CLIB`) rather than a fixed pool. `lv_conf.h` notes the alternative. Fragmentation over days of uptime is untested. Debug builds log the heap at boot and every 60 s.
- Exceptions: `-fexceptions` is on (Arduino core flag, see Q-11) and the code has no `try`, `catch` or `throw`. The saving from turning it off is unknown.
- Optimisation level: `release` uses `-Os`. `-O2` may be a little faster. Not measured.

## 2. Recommendations

Two phases. Phase A can be done now. Phase B waits for the bench tests (#57 to #63) and the profiling run. Effort is a rough guess.

### Phase A: safe to do before bench testing

R-05, R-06 and R-10 change the shipped binary, so land them first. The bench checks M-1 to M-7 then test the firmware that will ship. R-07 and R-09 do not touch the binary and can go in any order.

| ID | Change | Why | Effort | How to verify |
|---|---|---|---|---|
| R-05 | **Done 2026-12-07.** Set `LV_USE_OBSERVER 0` in `include/lv_conf.h`. `release` size unchanged (text 468,483 B, data 253,520 B, bss 10,993 B, total 732,996 B). All seven envs build, 316 native cases pass. No Wokwi run: the binary is identical in size and the item is config only. | Removes an unused feature from the config. No size change expected, the linker already drops it. | done | `pio run -e` for `release` and the four `test-wokwi*` envs. Compare `release` size with 732,980 B. |
| R-10 | **Done 2026-12-07.** Added `-fno-exceptions` to `build_src_flags` (project sources only). `release` text 468,483 to 463,619 B (-4,864 B), data 253,520 to 253,020 B (-500 B), total 732,996 to 727,632 B (-5,364 B, -0.7%). All seven envs link, 316 native cases pass, Wokwi parts 1 and 6 pass. | The code never throws. The saving is unknown, so measure it. | done | Build all envs. If the core or a library needs exceptions it will not link: drop the change. Compare `release` size. |
| R-11 | **Done 2026-12-07.** Deleted `docs/baseline/` (`size.md` and `serial-test-wokwi.txt`, both pre-restructure and stale). Fixed the references in `README.md`, `.github/workflows/README.md`, `docs/architecture.md` and `docs/test.md` (stray `D-05e` ID), and updated the `CLAUDE.md` work plan. | `size.md` said it was stale; the log was only linked from it. | done | Grep for `baseline/` finds only `restructure.md`. |
| R-08 | **Done 2026-12-07.** Deleted `docs/restructure.md` after moving the two pieces the hardware issues needed (the legacy NVS layout into `docs/config.md`, the smoke check into `docs/test.md`) and repointing #57 and #63. Removed the item-ID references from `decisions.md` and the Wokwi scenario, and updated `CLAUDE.md`. The file stays in git history. | Biggest single doc, and it was history. | done | Grep for `restructure` finds only history notes. |
| R-06 | **Tried 2026-12-07, reverted (`LV_USE_THEME_DEFAULT` stays 1).** With 0, `release` text 463,619 to 458,595 B, data 253,020 to 252,492 B, bss 10,993 to 10,985 B, total 727,632 to 722,072 B (-5,560 B). All seven envs build, 316 native cases pass, Wokwi parts 3 and 6 pass. Not kept because "screens look unchanged" cannot be shown: the Wokwi scenarios check log lines, not pixels, and the project styles backgrounds itself but not every text colour, padding or border that the default theme supplied. Retry on the bench: set the flag to 0, flash, and compare the Oil, Key, Lock, Config and Error screens by eye against the current firmware. If they match, the saving is 5.5 KB. | Possible small flash and RAM saving, and a clearer "one theme" story. | open (bench) | Build all envs, then Wokwi parts 3 and 6, then a visual check on the display. |
| R-07 | **Skipped 2026-12-07, by the item's own rule (the result is longer).** Six of the 15 bindings reach a nested member (`pressure.unit`, `temperature.offset`, ...), which a plain member pointer cannot name. A template binding needs a two-level member-pointer form next to a one-level form, plus an alias per binding with a long `&Settings::pressure, &SensorSettings<PressureUnit>::unit, so::LIST` argument list. The firmware builds with `-std=gnu++17`, so lambda template arguments (C++20) are not an option. The macro is 12 lines plus 15 one-line uses and is `#undef`'d right after. No code changed. | Core Guidelines ES.30 (avoid macros). Cosmetic. Skip if the result is longer. | skipped | `pio test -e native` (316 cases, with sanitizers), including `test_settings_menu` and `test_settings_store`. |
| R-09 | **Done 2026-12-07.** Removed the diagrams whose topic has a prose doc or is derivable from code: 01 (architecture), 02 (hardware), 10 (settings), 11 (config menu), 14 (logging and test contract), 15 (class maps). Nine flow diagrams remain (03 to 09, 12, 13). Trimming those further is optional and needs a judgement on who reads them. | Fewer files to keep aligned with the code. | done | Greps found no remaining links to the deleted files. |

Phase A order: R-05, R-10, R-07, then R-06 when Wokwi quota allows. R-05, R-10 and R-07 are settled (R-07 skipped). R-06 works in code but needs a visual check on the display, so it moves to the bench session with #57 to #63. R-08, R-09 and R-11 are done. Record each size result in this file.

### Phase B: after bench testing and profiling

| ID | Change | Why | Effort | Needs |
|---|---|---|---|---|
| R-01 | Close the hardware checks #57 to #63 (M-1 to M-7). | Wokwi cannot show ADC non-linearity, sender conditioning (Q-17), the 3050 mV limit (Q-18), the real display or loop timing. This is the main risk left. | bench time | Phase A binary flashed. |
| R-02 | On the bench, log loop pass time, heap (free, min free, largest block) over a long run, and ADC jitter. Decide R-03 and R-04 from the numbers. | Every performance item in 1.4 is a guess until then. `LogHeapBudget` already exists. | small | R-01 setup. |
| R-03 | If R-02 shows the loop is busy, limit ADC reads to one per 2 to 5 ms inside `AnalogChannel` (keep the averaging window as is). | Up to 1 kHz reads for a signal that changes in seconds. | small | R-02 data and a new `Q-` decision, because it touches Q-21. |
| R-04 | Compare heap fragmentation under `LV_STDLIB_CLIB` and `LV_STDLIB_BUILTIN` (pool) if R-02 shows a shrinking largest block. | Deterministic memory for a long-running device. | small | R-02 data. `[T]` strings are unaffected. |

## 3. Not recommended

- Merging `Navigator` and `MenuNavigator` (different concerns, see 1.3).
- Removing the test hooks or the 9-part Wokwi suite (only UI-layer coverage).
- Trimming fonts or icon formats (no flash pressure, small saving, more asset work).
- Rewriting the `KeyValueStore` or `Panel` interfaces (they have real second users: tests and six panels).

## 4. How the numbers were produced

- Size: `pio run -e release -t size` in two `git archive` copies under the session scratchpad (`main` with the Q-11 pins and flag changes above, `v2` as committed). Symbol sizes from `xtensa-esp32-elf-nm -S` on the v2 `firmware.elf`.
- Line counts: `wc -l` over `.cpp`, `.h` and `.c` excluding `icons`, `lv_conf` and `fonts`.
- Tests: `pio test -e native` on `v2`: 316 cases, all passed.
- Singleton, allocation and `virtual` counts: `git grep` on each branch.
- No Wokwi runs were made, so none of the CI minutes were used.
