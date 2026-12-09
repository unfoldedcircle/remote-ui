## MODIFIED Requirements

### Requirement: Main page tile
A media player tile SHALL show the entity icon, or the artwork (100 px, scaled to fit) instead of the icon when artwork is available, the entity name and the media title as its status line. The icon SHALL be shown at 40 % opacity while the state is Off or Unavailable. Tapping the icon SHALL send `media_player.on` when the state is Off and `media_player.play_pause` otherwise. A spinner SHALL be shown over the icon while a command sent to the entity has been in flight for more than 200 ms. A disabled entity SHALL show a ban icon instead.

#### Scenario: Tap while playing
- **WHEN** the user taps the tile icon of a Playing player
- **THEN** `media_player.play_pause` is sent

#### Scenario: Artwork arrives
- **WHEN** artwork becomes available for the player
- **THEN** the tile shows it in place of the icon

#### Scenario: Unavailable player
- **WHEN** a media player without artwork reports state `unavailable`
- **THEN** its tile icon is shown at 40 % opacity
