## Why

An activity page can switch a light and set its brightness or colour temperature with a toggle or
slider item, but its colour only on the light's own detail screen. A user who wants to pick the
colour of the room light while watching a film leaves the activity for it. remote-core adds the
`color_wheel` user interface item for this; the UI does not render it yet.

## What Changes

- A new `color_wheel` item on activity pages shows the hue and saturation wheel of the light
  detail screen for one light (`color_wheel.entity_id`), with a knob on the light's colour.
- A touch anywhere on the square around the wheel picks a colour; a touch outside the rim picks
  the nearest colour on the rim. A tap jumps the knob there. The colour is sent as `light.on` with
  `hue` and `saturation`, on release (`update_mode` `on_release`, the default) or also every
  200 ms while dragging (`live`), as on a slider item. The brightness is not changed; an off light
  is switched on.
- The knob shows the picked colour at once and then follows the light; it returns to the light's
  colour when the light does not confirm within 3 s.
- The label follows the slider item: the entity name (`color_wheel.show_name`), otherwise the
  item's `text`, otherwise none; above (`label_position` `top`, the default) or below the wheel.
- An off light dims the wheel, an unknown colour hides the knob, an unavailable light and a light
  without the `color` feature are shown with the red mark like the other page widgets.
- Remote entity pages do not render the item; the core does not allow it there.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `activities`: "Activity UI pages" renders the `color_wheel` item type.
- `entity-detail-controls`: the color wheel widget on activity pages, next to the slider and
  toggle widgets it shares its label rules, update modes and unavailable look with.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API: the item type `color_wheel` and the `color_wheel` object of `UserInterfaceItem`
  (`entity_id`, `show_name`, `label_position`, `update_mode`) in activity pages, added in
  remote-core (core-api `doc/ui-widgets.md#color-wheel`). `execute_entity_command` with the
  existing `light.on` and its `hue` and `saturation` parameters, `entity_change` with the `hue`,
  `saturation` and `state` attributes, `get_entity` for the features. The core-simulator release
  does not contain the item yet.
- Code: new `ColorWheelWidget.qml` and `src/ui/entity/colorWheel.*`; `Activity.qml`,
  `uiController.cpp`, `remote-ui.pro`, `main.qrc`, `en_US.ts`. The light detail screen and its
  `LightColorWheel` are not changed.
- Tests: new `test/ui/test_color_wheel.cpp`.
- Docs: `CHANGELOG.md`, `docs/design-system.md` (the color wheel item).
- Third-party code and assets: none.
