Two phases, one pull request each. Phase 1 is C++ only and file-disjoint from phase 2 except
`remote-ui.pro`; phase 2 needs `ToggleFeature` and `commandResult` from phase 1. The remote-core
change with the `toggle` item type must be in the core-simulator before 3.2.

## 1. Toggle feature and command result

- [x] 1.1 `src/ui/entity/toggleFeature.h/.cpp`: default feature, support, on state and command
      per entity type and feature; added to `HEADERS` and `SOURCES` in `remote-ui.pro`.
- [x] 1.2 `uiController.cpp`: register the `ToggleFeature` QML singleton.
- [x] 1.3 `Base::commandResult(command, success)`; `EntityController` emits it where it calls
      `commandFinished()`.
- [x] 1.4 `test/ui/test_toggle_feature.cpp` and its target in `test/ui/CMakeLists.txt`: every
      row of the feature table, the states Unknown and Standby (on), the command with and
      without the toggle feature, shuffle with its parameter, a remote with `toggle` only
      (unsupported), unsupported types and features.
- [x] 1.5 `test_entity_controller.cpp`: a failed command emits `commandResult`. An executed
      command needs a core answering the request, which the test has not; the emit sits next to
      the tested `commandFinished()` call.

## 2. Toggle widget

- [x] 2.1 `src/qml/components/ToggleWidget.qml`: switch, label, icon, the two label positions,
      the unavailable and unsupported looks; added to `resources/qrc/main.qrc`.
- [x] 2.2 Tap handling: command, optimistic state, 3 s fallback, failed command, one command
      at a time, refusal for an unavailable entity.
- [x] 2.3 `Activity.qml`: the `toggle` item type with its defaults.
- [x] 2.4 `Remote.qml`: the `toggle` item type, bound to the remote entity of the screen.
- [x] 2.5 `resources/translations/en_US.ts`: the "%1 is unavailable" notification of the widget
      with its translator comment.
- [x] 2.6 `docs/design-system.md`: the toggle item in the component table.
- [x] 2.7 `CHANGELOG.md`, "Unreleased", "Added".

## 3. Verification

- [x] 3.1 `make test`, `./cpplint.sh`, `./design-check.sh`; `make macos` builds without
      translation churn.
- [ ] 3.2 Desktop simulator (`UC_MODEL=DEV`) against the core-simulator: a toggle for a switch
      without `toggle`, a light, a media player's power, mute and shuffle, a climate and a
      remote; sizes
      1 × 1, 2 × 1 and 4 × 1 with both label positions; an unavailable entity; a feature the
      entity lacks; a command that fails; a page swipe that starts on the item; a toggle on
      the page of a remote entity, with and without a `toggle` object.
- [ ] 3.3 Device: the haptic click.
- [x] 3.4 `openspec validate toggle-widget --strict`.

## Workflow follow-up

- Archive the change after the last pull request is merged.
