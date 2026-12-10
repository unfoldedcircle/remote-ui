## 1. Widgets

- [x] 1.1 `SliderWidget.qml`: one corner mark on the root; remove the inline marks of the
      default, bar and buttons styles and the room made for them.
- [x] 1.2 `SensorWidget.qml`: root `Item` with the column and a corner mark.

## 2. Docs

- [x] 2.1 `docs/design-system.md` section 7; `CHANGELOG.md`.

## 3. Verification

- [ ] 3.1 Simulator: an unavailable sensor and slider (each style, horizontal and vertical) show
      the mark in the top right corner, as in the web configurator's preview.
- [x] 3.2 Build, `make test`, `./design-check.sh`, `qmllint`.
