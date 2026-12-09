## Why

An activity tile shows its icon at 40 % opacity in every state but On. An activity tile is almost
always seen while the activity is Off, so its icon almost always looks dim. The profile page header
dims its background image with a fixed 70 % black scrim that the user cannot change, unlike the
backgrounds of activity and remote UI pages
([feature-and-bug-tracker#557](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/557)).
Climate and media player tiles also handle Unavailable differently from every other entity: their
icon stays lit.

## What Changes

- An activity tile icon is lit in every state except Unavailable: Off, Running, Completed,
  Error, Timeout and Unknown no longer dim it.
- A climate tile icon and a media player tile icon are dimmed while the entity is Unavailable,
  like the icons of the other entity types. The on/off control of those tiles is unchanged.
- A profile page can set the dim of its background image with the new optional page field
  `image_dim`, a percentage from 0 to 80. A missing or invalid value gives 70 %, the current dim,
  so every existing page looks as before. The fade to black at the bottom of the header is not
  changed.
- The remote shows the setting only; it is set in the Web Configurator.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `activities`: when the icon of an activity tile is dimmed.
- `entity-detail-controls`: the climate tile icon is dimmed while Unavailable ("Entity tile
  content").
- `media-player`: the media player tile icon is dimmed while Unavailable ("Main page tile").
- `pages`: the dim of the page header background image follows the page's `image_dim`.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API: the new optional field `image_dim` (number, percent) of a profile page, in the
  `get_pages` and `get_page` responses and the `new` / `change` page events. It is added in
  remote-core and the Web Configurator together with this change; the UI does not send it.
- Code: `core/structs.h`, `core/core.cpp` (page parsing), `ui/page/page.*`, `ui/page/pages.*`,
  `ui/uiController.cpp`, `qml/components/Page.qml`, `qml/components/entities/Base.qml`.
- Tests: the normalisation of `image_dim` and the page model role (`test/ui`).
- Docs: `CHANGELOG.md`.
- Third-party code and assets: none.
