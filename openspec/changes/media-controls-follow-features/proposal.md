## Why

An integration can change the features of a media player while it plays: Apple Music offers shuffle and
repeat for an album, but not for a radio station or a list such as "Heavy Rotation". The media widget and
the media player screens kept the buttons of the moment they were created. A button without a function
stayed, and a newly supported one was missing, until the activity or the screen was opened again.

## What Changes

- The controls of the media widget and of the media player screens that depend on a feature follow the
  features of the entity while they are shown: shuffle, repeat, browse, sources, the progress area and
  seeking.
- The search button and the play buttons of the media browser follow them as well.
- A running search in the media browser ends when the player loses `search_media`: the button that ends it
  disappears with the feature, but the browser stayed in search mode and kept sending searches.
- A player with `search_media` and without `browse_media` opens the media browser in search mode. The browse
  button was already shown for it, but the browser requested the root, which the player doesn't support.
- Search results are a list also while the coverflow is on; they were not visible there, and a browser that
  opens in search mode has no way to switch.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `media-player`: new requirements "Controls follow the features", "Media search follows the features" and
  "Media browser of a player that can only be searched"; "Media search" and "Coverflow view" are changed.

## Impact

- `src/ui/entity/entity.h`; `MediaComponent.qml`, `MediaBrowser.qml` and the five media player screens in
  `src/qml/components/entities/`.
- `test/ui/test_media_player_controls.cpp`, `test/ui/CMakeLists.txt`, `CHANGELOG.md`.
- Remote Two and Remote 3. No core version dependency: the UI already applies the features of an
  `entity_change` event.
