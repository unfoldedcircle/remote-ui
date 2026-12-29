## 1. Features in QML

- [x] 1.1 `testMediaPlayerControls`: the real media widget and the five media player screens with changing
      features; it fails before the fix.
- [x] 1.2 `Base`: `features` property that notifies with `featuresChanged`.
- [x] 1.3 `MediaComponent.qml`, `MediaBrowser.qml` and the media player screens: bind to `features`.
- [x] 1.4 `CHANGELOG.md`.

- [x] 1.5 `MediaBrowser.qml`: end the search with `search_media`, open in search mode without `browse_media`,
      show the results as a list with the coverflow on; cases in `testMediaPlayerControls` that fail before.

## 2. Verification

- [x] 2.1 `make test`, `./cpplint.sh`, `./design-check.sh`, desktop build.
- [ ] 2.2 Remote or simulator: with an activity open, play an album and then a radio station in an app whose
      integration changes the features; shuffle and repeat disappear and come back with the next album.
