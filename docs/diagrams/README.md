# Code diagrams

Mermaid diagrams of the firmware, drawn from the source. GitHub and VS Code render them. For the prose, see [architecture.md](../architecture.md); for the log contract, see [test.md](../test.md). Architecture overview, hardware, settings, the config menu, logging and class maps are not drawn: [architecture.md](../architecture.md), [hardware.md](../hardware.md), [config.md](../config.md) and the code cover them.

| File | Topic | Diagrams |
|---|---|---|
| [03-boot-sequence-and-fatal-paths.md](03-boot-sequence-and-fatal-paths.md) | Boot sequence and fatal paths | 2 |
| [04-one-loop-pass-app-tick.md](04-one-loop-pass-app-tick.md) | One loop pass: `App::Tick()` | 1 |
| [05-input-pipeline.md](05-input-pipeline.md) | Input pipeline | 3 |
| [06-navigation-core-navigator.md](06-navigation-core-navigator.md) | Navigation: `core::Navigator` | 4 |
| [07-screens-and-panel-lifecycle.md](07-screens-and-panel-lifecycle.md) | Screens and panel lifecycle | 3 |
| [08-sensing-pin-to-needle.md](08-sensing-pin-to-needle.md) | Sensing: pin to needle | 2 |
| [09-gauge-motion-and-dead-band.md](09-gauge-motion-and-dead-band.md) | Gauge motion and dead-band | 1 |
| [12-error-pipeline.md](12-error-pipeline.md) | Error pipeline | 4 |
| [13-display-and-theme.md](13-display-and-theme.md) | Display and theme | 2 |

When code changes a flow drawn here, update the diagram in the same commit.
