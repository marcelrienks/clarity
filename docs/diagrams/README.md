# Code diagrams

Mermaid diagrams of the firmware, drawn from the source. GitHub and VS Code render them. For the prose, see [architecture.md](../architecture.md); for the log contract, see [test.md](../test.md).

| File | Topic | Diagrams |
|---|---|---|
| [01-architecture.md](01-architecture.md) | Architecture | 2 |
| [02-hardware-and-pins.md](02-hardware-and-pins.md) | Hardware and pins | 2 |
| [03-boot-sequence-and-fatal-paths.md](03-boot-sequence-and-fatal-paths.md) | Boot sequence and fatal paths | 2 |
| [04-one-loop-pass-app-tick.md](04-one-loop-pass-app-tick.md) | One loop pass: `App::Tick()` | 1 |
| [05-input-pipeline.md](05-input-pipeline.md) | Input pipeline | 3 |
| [06-navigation-core-navigator.md](06-navigation-core-navigator.md) | Navigation: `core::Navigator` | 4 |
| [07-screens-and-panel-lifecycle.md](07-screens-and-panel-lifecycle.md) | Screens and panel lifecycle | 3 |
| [08-sensing-pin-to-needle.md](08-sensing-pin-to-needle.md) | Sensing: pin to needle | 2 |
| [09-gauge-motion-and-dead-band.md](09-gauge-motion-and-dead-band.md) | Gauge motion and dead-band | 1 |
| [10-settings-and-persistence.md](10-settings-and-persistence.md) | Settings and persistence | 3 |
| [11-config-menu.md](11-config-menu.md) | Config menu | 3 |
| [12-error-pipeline.md](12-error-pipeline.md) | Error pipeline | 4 |
| [13-display-and-theme.md](13-display-and-theme.md) | Display and theme | 2 |
| [14-logging-test-contract-and-build-environments.md](14-logging-test-contract-and-build-environments.md) | Logging, test contract and build environments | 3 |
| [15-class-maps.md](15-class-maps.md) | Class maps | 4 |

When code changes a flow drawn here, update the diagram in the same commit.
