## ADDED Requirements

### Requirement: Video stream widget on activity pages
An activity page SHALL render a `video_stream` item as the live picture of its entity, or as its still picture with
`live` false. It SHALL only play while its page is the current one, the activity screen is open and no fullscreen web
view or video stream is open. Its `fit` SHALL replace the entity's. A tap SHALL open the fullscreen video stream.

#### Scenario: Fullscreen from the widget
- **WHEN** the user taps a video stream widget
- **THEN** the video stream opens fullscreen and the widget ends its own connection until it is closed

#### Scenario: No still picture
- **WHEN** a widget has `live` false and its entity has no `snapshot_url`
- **THEN** the widget shows the icon and the name of the entity
