## 1. Media widget

- [x] 1.1 `MediaComponent.qml`: `showControls` property; shuffle and repeat need their feature;
      the row height counts only with `showControls` and a visible button.
- [x] 1.2 `Activity.qml`: pass `media_player.show_controls` of the item, `true` unless it is
      `false`.
- [x] 1.3 `Page.qml`: the activity bar takes the setting of the media widget whose entity it
      shows.
- [x] 1.4 `CHANGELOG.md`, "Unreleased": "Added" for the setting, "Fixed" for shuffle and
      repeat without their feature.

## 2. Verification

- [ ] 2.1 Simulator: a widget without the setting shows the row; with `show_controls: false`
      the row is hidden and the artwork grows; a player without shuffle and repeat hides
      both buttons; the activity bar follows the widget.
- [x] 2.2 `./design-check.sh`.
