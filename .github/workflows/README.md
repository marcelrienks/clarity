# GitHub Actions

One workflow: [`ci.yml`](ci.yml). It runs on pull requests (opened, synchronize, reopened, ready for review), on pushes to `main` and tags, and on manual runs (`workflow_dispatch`). The "Runs on" column below lists the triggers per job.

| Job | Runs on | What it does |
|---|---|---|
| `lint` (Lint) | pull requests, and pushes to `main` and tags | `tools/check_format.sh` (clang-format 23.1.5 against `.clang-format`) `tools/check_layering.sh` (`lib/core` must not include Arduino, LVGL, FreeRTOS or ESP-IDF headers; the UI layers must not include `hal/` or `Arduino.h`) and `tools/check_test_events.py` (every `[T]` string a Wokwi scenario waits for exists in `test_events.h`, and `log_t` only takes constants from it) |
| `check` (Static analysis) | pull requests, and pushes to `main` and tags | `pio check -e release --fail-on-defect=low` (cppcheck), then `tools/run_clang_tidy.sh` (clang-tidy 23.1.4 with `.clang-tidy` over `release`, `test-wokwi`, `test-wokwi-release`, `test-wokwi-splash` and `test-wokwi-failinit`, so the `#ifdef` test code is checked too) |
| `native-test` (Native tests) | pull requests, and pushes to `main` and tags | `pio test -e native`: the host unit tests for `lib/core`, under AddressSanitizer and UndefinedBehaviorSanitizer |
| `build` (Build `<env>`; matrix: `release`, `debug-upload`, `debug-local`, `test-wokwi`, `test-wokwi-release`, `test-wokwi-splash`, `test-wokwi-failinit`) | pull requests, and pushes to `main` and tags | `pio run`, then `pio run -t size` (written to the job summary), uploads `firmware.bin`, `firmware.elf` and `firmware.map` as the `firmware-<env>` artifact (14 days) |
| `wokwi` (Wokwi scenario) | pull requests from this repository that are not drafts, and manual runs; needs `build` to pass | downloads the four `test-wokwi*` firmware artifacts and runs `test/wokwi/wokwi_test_automation.sh` (the 9 scenario parts) |

Job timeouts: lint 5 min, native tests 10, build 20, static analysis 30, Wokwi 25. The workflow has `permissions: contents: read` only. A pull request runs once (`pull_request`); `push` is limited to `main` and tags so a branch is not built twice. The actions are on their Node 24 majors (`checkout` v7, `setup-python` v7, `cache` v6, `upload-artifact` v7, `download-artifact` v8). `~/.platformio` is cached, keyed on `platformio.ini`. PlatformIO Core (6.2.0) and Wokwi CLI (v0.29.1) are pinned in the `env:` block of `ci.yml`. A new push to the same ref cancels the run in progress.

## Wokwi job

- Needs the repository secret `WOKWI_CLI_TOKEN` (token from <https://wokwi.com/dashboard/ci>; Settings, Secrets and variables, Actions). The job fails with a clear error if it is missing.
- One full run costs about 11 Wokwi CI minutes against the monthly quota. That is why it skips pushes, drafts and forks (forks get no secrets).
- Wokwi cuts every session at 5 minutes, so the scenario is split into 9 parts (see [docs/test.md](../../docs/test.md)). To debug one part, run `wokwi-cli` on that part locally instead of re-running the whole job.

## Not in CI yet

There is no size regression gate. The `build` job prints the size of every env in its job summary.

`pio check` does not run clang-tidy here: PlatformIO's own invocation cannot parse the xtensa toolchain headers and reports false positives from half-parsed standard library types. `tools/run_clang_tidy.sh` builds a compile database clang can use (`tools/make_tidy_db.py`) and runs the same `.clang-tidy`. Run it locally with `clang-tidy` and `pio` on `PATH`.

## Manual run

Actions, CI, Run workflow. This also runs the `wokwi` job.
