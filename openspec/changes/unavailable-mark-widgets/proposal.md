## Why

On an activity page only the sensor, select, slider, number and toggle items show that their
entity is unavailable. A text or icon button, the media widget and the web view widget of an
unavailable entity look available, and a tap sends a command that cannot arrive. The web
configurator's page preview now marks every widget of an unavailable entity with the red
link-slash in its top right corner, so the remote and the editor disagreed.

## What Changes

- The text and icon command buttons, the media widget and the web view widget of an activity
  page show the red link-slash mark in their top right corner, 10 px from the edges, while
  their entity is unavailable. A button is marked by the entity of its command.
- Only the mark is added. How these widgets are dimmed while unavailable needs a design
  decision first and is not part of this change.
- The buttons of a remote entity's pages are unchanged: the screen itself shows that the remote
  is unavailable.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `entity-detail-controls`: the unavailable mark on the remaining widgets of an activity page.

## Impact

- `src/qml/components/UnavailableMark.qml` (new, registered in `resources/qrc/main.qrc`).
- `ButtonIcon.qml`, `MediaComponent.qml`, `WebViewWidget.qml`, `Activity.qml`.
- `docs/design-system.md`, `CHANGELOG.md`.
