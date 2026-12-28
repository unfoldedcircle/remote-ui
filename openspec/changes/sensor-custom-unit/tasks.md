## 1. Sensor entity

- [x] 1.1 Unit tests for the order of the units and for `custom_unit` in the state line.
- [x] 1.2 `Sensor`: keep the default unit apart from the reported one and resolve the unit in `getUnit()`.

## 2. Widget and docs

- [x] 2.1 `SensorWidget.qml`: use `unit` only.
- [x] 2.2 `CHANGELOG.md`.

## 3. Verification

- [x] 3.1 `make test`, `./cpplint.sh`, `./design-check.sh`.
- [ ] 3.2 Simulator: a sensor with `custom_unit` and without `unit` shows the unit on its tile, its screen and
      an activity page.
