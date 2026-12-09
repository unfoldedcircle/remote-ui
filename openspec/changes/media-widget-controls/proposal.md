## Why

The media widget of an activity always shows a row of control buttons below the media
information: shuffle, repeat, browse and sources. For a video player, shuffle and repeat are of
no use, take space from the artwork and are easily tapped by mistake; on a player without the
feature the tap fails with an error
([feature-and-bug-tracker#776](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/776)).

## What Changes

- A `media_player` item can turn its row of control buttons off with the new item setting
  `media_player.show_controls` (default `true`). A widget without the setting, as every
  existing one, shows the row.
- The activity bar on the pages, when it shows the activity's first media widget, follows the
  setting of that widget.
- The shuffle and repeat buttons are only shown if the media player has the `shuffle` or
  `repeat` feature, as the browse and sources buttons and the media player screen already do.
- A row without a visible button no longer takes 80 px from the artwork.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `activities`: the controls row of the media widget on activity pages and in the activity bar.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API: the optional `media_player` object of `UserInterfaceItem` with `show_controls`,
  added in remote-core together with this change. An older core never sends it, and the widget
  then shows the row (ADR 0018).
- Code: `MediaComponent.qml`, `Activity.qml` (activity screen), `Page.qml` (activity bar).
- Tests: none; the change is QML presentation only, see design.md.
- Docs: `CHANGELOG.md`.
- Third-party code and assets: none.
