## 1. Mark

- [x] 1.1 `UnavailableMark.qml`: the red link-slash in the top right corner, 10 px from the
      edges, while the entity is loaded and not enabled; registered in `main.qrc`.
- [x] 1.2 `ButtonIcon.qml`: optional `markEntityId`; `Activity.qml` passes the command entity of
      text and icon items.
- [x] 1.3 `MediaComponent.qml`, `WebViewWidget.qml`: the mark for their entity.

## 2. Docs

- [x] 2.1 `docs/design-system.md`, section 7; `CHANGELOG.md`, "Unreleased", "Changed".

## 3. Verification

- [ ] 3.1 Simulator: an activity page with a text and an icon button, a media widget and a web
      view widget shows the mark on each while its entity is unavailable and hides it again
      when the entity is available; the buttons of a remote entity's pages show no mark.
- [x] 3.2 `./design-check.sh`, `./cpplint.sh`, `qmllint`, build, unit tests.
