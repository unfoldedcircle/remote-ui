Two phases, one pull request or one commit each. Phase 1 is C++ only; phase 2 needs the
`ColorWheel` singleton and `ColorWheelDisc` from phase 1. The `activities` delta assumes the
`toggle-widget` change is archived first. The remote-core change with the `color_wheel` item type
must be in the core-simulator before 3.2.

## 1. Color wheel geometry and drawing

- [x] 1.1 `src/ui/entity/colorWheel.h/.cpp`: `ColorWheel` (config defaults, support, state, pick,
      position, color, command) and `ColorWheelDisc`; added to `HEADERS` and `SOURCES` in
      `remote-ui.pro`.
- [x] 1.2 `uiController.cpp`: register the `ColorWheel` QML singleton and the `ColorWheelDisc`
      type in the module `ColorWheel 1.0`.
- [x] 1.3 `test/ui/test_color_wheel.cpp` and its target in `test/ui/CMakeLists.txt`: defaults
      and unknown values, support with and without `color` and with features not loaded, state
      of a light with known and unknown colour, pick at the rim, centre and outside it,
      `position()` as the inverse of `pick()` for every hue, clamping, the command parameters, and
      the drawn disc against the geometry.

## 2. Color wheel widget

- [x] 2.1 `src/qml/components/ColorWheelWidget.qml`: label, square, wheel, knob, the off, unknown,
      unavailable and unsupported looks; added to `resources/qrc/main.qrc`.
- [x] 2.2 Touch handling: pick on press and drag, clamping to the rim, `preventStealing`, haptic
      click on release, `on_release` and `live` sending, optimistic colour, 3 s fallback, failed
      command, refusal for an unavailable entity.
- [x] 2.3 `Activity.qml`: the `color_wheel` item type with its defaults.
- [x] 2.4 `resources/translations/en_US.ts`: the "%1 is unavailable" notification of the widget
      with its translator comment.
- [x] 2.5 `docs/design-system.md`: the color wheel item.
- [x] 2.6 `CHANGELOG.md`, "Unreleased", "Added".

## 3. Verification

- [x] 3.1 `make test`, `./cpplint.sh`, `./design-check.sh`; `make linux` builds without
      translation churn.
- [ ] 3.2 Desktop simulator (`UC_MODEL=DEV`) against a core-simulator with the `color_wheel`
      item: sizes 2 × 2, 3 × 3, 4 × 2 and 2 × 4 with both label positions; `live` and
      `on_release`; a light that is off, one without a reported colour, an unavailable one and one
      without `color`; a page swipe that starts beside and on the wheel.
- [ ] 3.3 Device: the haptic click, and dragging with several wheels on a page at 50 to 60 fps.
- [x] 3.4 `openspec validate color-wheel-widget --strict`.

## Workflow follow-up

- Archive the change after the `toggle-widget` change and the last pull request are merged.
