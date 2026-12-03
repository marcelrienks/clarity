# Coding Standards

Naming follows the Google C++ Style Guide with one change: constants are `ALL_CAPS`, not `kName`. Formatting is whatever `.clang-format` produces and checks are whatever `.clang-tidy` enables; those two files are the source of truth, and CI runs both (`tools/check_format.sh`, `tools/run_clang_tidy.sh`). Run them before pushing.

## Naming

| Thing | Rule | Example |
|---|---|---|
| Files | `lowercase_with_underscores`, `.h` and `.cpp` | `oil_pressure_sensor.h` |
| Classes, structs, enums, type aliases | `PascalCase` | `ScreenManager`, `ThemeColors` |
| Enum values | `PascalCase` | `ButtonEvent::Short` |
| Functions and methods | `PascalCase` | `Apply()`, `ResolveDisplay()` |
| Locals and parameters | `lowercase_with_underscores` | `long_press_ms` |
| Member variables | `lowercase_with_underscores_` | `applied_revision_` |
| Public struct fields | `lowercase_with_underscores`, no trailing underscore | `brightness_pct`, `key_present` |
| Constants (`constexpr`, `const`, static) | `ALL_CAPS_WITH_UNDERSCORES` | `LOOP_MAX_SLEEP_MS` |
| Macros | `ALL_CAPS`, avoid; prefer `constexpr` | `CLARITY_DEBUG` |
| Namespaces | `lowercase` | `clarity::core` |
| Booleans | read like a question | `is_ready`, `HasActive()`, `ShouldUpdate()` |

- No `I` prefix needed: the code has no interfaces except `KeyValueStore`. Add an interface only when a second implementation exists (tests count).
- Names say what a thing is, not its type. Abbreviations only when universal (`adc`, `lv_obj_t`).
- Units go in the name: `sample_ms`, `brightness_pct`, `pressure_bar`.

## Structure

- `lib/core` is pure C++ with no Arduino, LVGL, FreeRTOS or IDF includes. `src/ui`, `src/panels` and their headers include no `hal/` header or `Arduino.h`, and `src/hal` includes no `ui/` or `panels/` header (`tools/check_layering.sh`, both rules). Put decisions there so they are host-testable.
- Code in `src` and `include` is in `namespace clarity`; `lib/core` is `clarity::core`.
- One owner per resource, dependencies passed by reference, no globals. See [architecture.md](architecture.md).
- No heap allocation in the frame path. Build LVGL objects in `Panel::Build()`, delete them only in `Panel::Exit()`.
- Anything shown by a Wokwi scenario goes through `log_t` with a constant from `include/utilities/test_events.h`.

## Comments

- Doc comments (`///` or `/** */`) on public classes and functions say what and why, not how.
- Do not leave commented-out code, history ("was X before") or banner separators.
- Reference decisions by ID (`Q-05`) only where the reason is not obvious; the IDs are in [decisions.md](decisions.md).

## Review checklist

1. Builds in every env (`release`, `debug-upload`, `debug-local`, the four `test-wokwi*`), no new warnings.
2. `pio test -e native` passes, and a new decision in `lib/core` has a test.
3. `tools/check_format.sh`, `tools/check_layering.sh`, `tools/check_test_events.py` and `tools/run_clang_tidy.sh` pass.
4. A changed `[T]` string changed its Wokwi scenario in the same commit.
5. Docs that describe the change are updated.
