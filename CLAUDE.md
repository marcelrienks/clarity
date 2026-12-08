# Clarity: Claude project context

## Work plan

- The restructure (main to v2) is complete; its plan, `docs/restructure.md`, was removed and is in git history (commit `0b6449b` and earlier). Remaining hardware checks (M-1 to M-7) are GitHub issues #57 to #63.
- `docs/todo.md` holds the post-restructure review of `main` against `v2` (items `R-01` to `R-11`, in two phases). Phase A can be done now; Phase B waits for the bench tests and profiling.
- v2.1 (branch `v2.1`, based on `v2`): the Cluster and Dash mounts, oil alarms, user-chosen screens with Config as the last screen, one view/active button model, notifications (key, lock, oil alarms, errors), session metrics, timing screens and an install guide. Scope, plan and decisions (`Q-22` to `Q-46`, all agreed except Q-30; work items `V-00` to `V-29`) are in `docs/v2.1/`; `docs/v2.1/architecture.md` predates the product reviews and is revised in V-00. Rebase onto `v2` when `v2` changes.
- Decision IDs (`Q-`) are defined in `docs/decisions.md`. Older restructure item IDs (`D-`, `A-`, `C-`, `B-`, `T-`, `H-`, `X-`) are no longer documented.
- Behaviour-changing items are gated on their `Q-` decision. Record outcomes in `docs/decisions.md`.
- Any change to a `[T]` log string updates the Wokwi scenario in the same commit.
- Do not commit or push unless asked. The draft PR (v2 to main) stays an unmerged draft until the hardware issues #57 to #63 are done.

## Build and test

- `pio` is not on `PATH`. Use `~/.platformio/penv/bin/pio` (or prepend `~/.platformio/penv/bin` to `PATH`).
- Envs: `release`, `debug-upload`, `debug-local`, `test-wokwi`, `test-wokwi-release`, `test-wokwi-splash`, `test-wokwi-failinit`. Build with `pio run -e <env>`.
- Wokwi scenario suite: `bash test/wokwi/wokwi_test_automation.sh` (builds nothing; run `pio run -e` for each of the four `test-wokwi*` envs first). 9 parts, about 11 minutes in total in CI, each under the 5 minute free-plan session cap.
- Wokwi runs cost CI minutes. Per change, run only the part that covers it: `bash test/wokwi/wokwi_test_automation.sh <part>` (for example `6`; several parts can be listed). Parts: 1 triggers, 2 errors and restoration, 3 theme follows the lights, 4 config sections, 5 config exit, 6 error panel on the release-like firmware, 7 splash interrupt, 8 init failure, 9 dead-band save. Run the full suite (no argument) only when the user asks, or at the end of a phase.

## Wokwi token

- The Wokwi CLI token is stored in the macOS Keychain as a generic password with service `WOKWI_CLI_TOKEN`. The user has authorised using it for Wokwi runs.
- Export it for the command only, never print or log it, never write it to a file:

```bash
export WOKWI_CLI_TOKEN="$(security find-generic-password -s WOKWI_CLI_TOKEN -w)"
```

- Do not read `~/.wokwi/*.tok`; use the keychain item.
- Without the token every scenario part fails at 0 s with `Missing WOKWI_CLI_TOKEN environment variable`, which is not a firmware failure.
