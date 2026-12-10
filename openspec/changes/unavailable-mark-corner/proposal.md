## Why

The web configurator's page preview draws the red unavailable mark of a sensor and a slider item
in the top right corner, like the toggle, button, media and web view items on the remote. The
remote still drew the mark of these two items before the label, so the editor and the remote
disagreed.

## What Changes

- Sensor and slider items draw the red link-slash mark in their top right corner, 10 px from the
  edges and not dimmed, in every slider style (default, bar, buttons).
- The label and the content no longer make room for the mark; a slider header without a label
  and value is no longer shown just for the mark.
- Select and number items keep the mark before the label.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `entity-detail-controls`: "Slider widget states" and "Unavailable look of page widgets".

## Impact

- `src/qml/components/SensorWidget.qml`, `src/qml/components/SliderWidget.qml`.
- `docs/design-system.md`, `CHANGELOG.md`.
