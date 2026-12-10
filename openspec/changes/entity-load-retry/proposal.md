## Why

When the remote-ui connects to a core that was just started, the core can answer a page of the
bulk entity load after the UI's 10 s request timeout. The UI ends the load at the first failed
page, so the entities of that and every later page are never loaded: their tiles show no name or
state, and each one logs `Base.qml: Unable to assign [undefined] to bool`, because the placeholder
object of a tile whose entity is not loaded lacks `commandInProgress`.

## What Changes

- A page of the bulk entity load that fails for a reason other than a rejection is requested
  again after 2 s, at most 3 times. Only then does the load end as before.
- The placeholder entity of a tile gets `commandInProgress`, so a tile whose entity is not
  loaded no longer logs a warning.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `entity-management`: "Bulk load of configured entities" retries a failed page.

## Impact

- `src/ui/entity/entityController.cpp/.h`, `src/ui/entity/commandRetryPolicy.cpp/.h`,
  `src/qml/components/entities/Base.qml`.
- `test/ui/test_command_retry_policy.cpp`; `CHANGELOG.md`.
