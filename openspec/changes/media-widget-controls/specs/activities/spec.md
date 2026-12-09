## ADDED Requirements

### Requirement: Media widget controls row
A media widget at least 320 px tall SHALL show a row of control buttons below the media information: shuffle with the `shuffle` feature, repeat with the `repeat` feature, browse with `browse_media` or `search_media`, and sources with `select_source` and a non-empty `source_list`. A row without a visible button SHALL give its height to the artwork.

#### Scenario: Existing widget
- **WHEN** an activity page has a `media_player` item without a `media_player` object, for a player with shuffle and repeat
- **THEN** the widget shows the shuffle and repeat buttons

#### Scenario: Player without shuffle and repeat
- **WHEN** a media widget shows a player without the `shuffle` and `repeat` features
- **THEN** the shuffle and repeat buttons are not shown

### Requirement: Media widget controls setting
The controls row of a media widget SHALL be hidden when the `media_player` item's `media_player.show_controls` is `false`; a missing `media_player` object, a missing field or a value that is not a boolean SHALL show the row. The activity bar SHALL use the setting of the activity's media widget whose entity it shows; with a touch slider entity it SHALL show the row. A hidden row SHALL give its height to the artwork.

#### Scenario: Controls turned off
- **WHEN** an activity page has a `media_player` item with `media_player.show_controls` `false`
- **THEN** the widget shows no control buttons and the artwork takes the row's height

#### Scenario: Activity bar
- **WHEN** a running activity whose media widget has `show_controls` `false` is shown in the activity bar
- **THEN** the bar's media widget shows no control buttons
