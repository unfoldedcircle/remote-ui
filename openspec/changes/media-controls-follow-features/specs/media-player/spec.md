## ADDED Requirements

### Requirement: Controls follow the features
The controls of the media widget and of the media player detail screens that depend on a feature SHALL follow the features of the entity while they are shown: the shuffle, repeat, browse and sources buttons, the progress area and the seek slider. The search button and the play buttons of the media browser SHALL follow them as well. Opening the activity or the screen again SHALL NOT be needed.

#### Scenario: Shuffle and repeat no longer supported
- **WHEN** a media widget or media player screen shows the shuffle and repeat buttons, and the core reports features without `shuffle` and `repeat`
- **THEN** both buttons disappear and the other controls stay

#### Scenario: Shuffle and repeat supported again
- **WHEN** the core then reports features with `shuffle` and `repeat`
- **THEN** both buttons are shown again

#### Scenario: Last button of the media widget removed
- **WHEN** the features no longer contain any that shows a button in the controls row of the media widget
- **THEN** the row disappears and the artwork takes its height

#### Scenario: Seeking no longer supported
- **WHEN** the core reports features with `media_duration` and `media_position`, but without `seek`
- **THEN** the progress stays visible and the slider cannot be moved
