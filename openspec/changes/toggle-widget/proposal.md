## Why

An activity page can show buttons, a media widget, sensor, select, slider and number widgets, but
nothing that shows and switches an on / off state. A user who wants to switch a light or mute an
amplifier from the page places two icon buttons, or one `toggle` button that does not show the
state
([feature-and-bug-tracker#462](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/462)).

## What Changes

- A new `toggle` item on activity pages shows a switch for a two-state entity feature: `on_off`
  of a switch, light, media player, climate or remote entity, and `mute` and `shuffle` of a
  media player. The
  item names the entity and the feature like a slider item (`toggle.entity_id`,
  `toggle.feature`); without a feature it is `on_off`.
- The pages of a remote entity render the `toggle` item as well, as a power switch for the
  remote entity itself. Until now they render text and icon items only. A remote needs the
  `on_off` feature; with `toggle` alone its state is unknown and the item is unsupported.
- A tap sends `toggle` (`mute_toggle`) to an entity with that feature, otherwise the on or off
  command from the state shown; shuffle sends `shuffle` with the opposite value.
- The switch changes at once and then follows the entity. It returns when the command fails or
  the entity does not confirm within 3 s.
- The label follows the slider item: the entity name (`toggle.show_name`), otherwise the item's
  `text`, otherwise no label and only the switch. The item's `icon` is shown before the label.
  `toggle.label_position` puts the label left of the switch (default) or above it.
- An unavailable entity and a feature the entity does not have are shown like on a slider item.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `activities`: "Activity UI pages" renders the `toggle` item type.
- `remote-entity`: "Custom UI pages" renders the `toggle` item type, bound to the remote itself.
- `entity-detail-controls`: the toggle widget on activity pages, next to the slider, number,
  sensor and select widgets it shares its label rules and its unavailable look with.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API: the item type `toggle` and the `toggle` object of `UserInterfaceItem`
  (`entity_id`, `feature`, `show_name`, `label_position`) in activity and remote-entity pages,
  added in remote-core together with this change (firmware 2.15.0).
  `execute_entity_command` with the existing `on`, `off`, `toggle`, `mute`,
  `unmute`, `mute_toggle` and `shuffle` commands and its result, `entity_change`, `get_entity`.
- Code: new `ToggleWidget.qml` and `src/ui/entity/toggleFeature.*`; `Activity.qml`,
  `Remote.qml`, `entity.h`, `entityController.cpp`, `uiController.cpp`, `remote-ui.pro`, `main.qrc`,
  `en_US.ts`.
- Tests: new `test/ui/test_toggle_feature.cpp`; `test_entity_controller.cpp`.
- Docs: `CHANGELOG.md`, `docs/design-system.md` (the toggle item in the component table).
- Third-party code and assets: none.
