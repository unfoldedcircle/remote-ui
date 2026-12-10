## 1. Bulk load

- [x] 1.1 `commandRetryPolicy`: `mayRetryEntityPage()` and `kEntityPageRetries`, with tests.
- [x] 1.2 `EntityController::loadAllEntities()`: request a failed page again after 2 s while
      `mayRetryEntityPage()` allows it and the load is still current.

## 2. Tile placeholder

- [x] 2.1 `Base.qml`: `commandInProgress` on the placeholder entity.

## 3. Docs

- [x] 3.1 `CHANGELOG.md`, "Unreleased", "Fixed".

## 4. Verification

- [ ] 4.1 Simulator: start the remote-ui before the core; all entities load and no
      `Base.qml` warning is logged.
- [x] 4.2 Build, `make test`, `./cpplint.sh`, `./design-check.sh`, `qmllint`.
