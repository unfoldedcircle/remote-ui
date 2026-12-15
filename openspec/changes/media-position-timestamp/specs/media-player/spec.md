## ADDED Requirements

### Requirement: Position timestamp
The media player SHALL read the optional attribute `media_position_updated_at` as an ISO 8601 date-time: the time at which the reported `media_position` was valid, on the remote's clock. A value without a time zone SHALL be read as UTC. A null value SHALL count as no timestamp, without a log line. Any other value that is not a date-time SHALL be ignored and logged, and the player SHALL behave as if the core had not reported it.

#### Scenario: Timestamp with microseconds and offset
- **WHEN** the core reports `media_position_updated_at` = "2026-12-15T07:30:00.123456+00:00"
- **THEN** it is read as 07:30:00.123 UTC

#### Scenario: Malformed timestamp
- **WHEN** the core reports `media_position_updated_at` = "yesterday"
- **THEN** the value is logged and the position counts from the arrival of the report

#### Scenario: Null timestamp
- **WHEN** the core reports `media_position_updated_at` = null
- **THEN** nothing is logged and the position counts from the arrival of the report

### Requirement: Shown position follows time
While the player is Playing, the shown position SHALL be the reported position, plus its age on arrival (see "Age of a reported position"), plus the time passed on the remote since it arrived, in whole seconds and within 0 and the media duration. The time passed SHALL include the time the remote was in standby and SHALL NOT depend on how often or how punctually the UI refreshes. The same report received again SHALL NOT restart the count.

#### Scenario: Late refresh
- **WHEN** a player at 1:00 plays and the UI is busy for 5 s
- **THEN** the next refresh shows 1:05

#### Scenario: Standby
- **WHEN** the remote sleeps for 2 minutes while a 10 minute track plays at 3:00 and the core reports the same position and timestamp again after the wakeup
- **THEN** the shown position is 5:00

#### Scenario: No duration
- **WHEN** a player without a media duration plays
- **THEN** the position stays where it was reported

### Requirement: Position while not playing
In every state other than Playing the shown position SHALL stand still. A player that leaves Playing without a new position SHALL keep the position it shows, and SHALL continue from it when it plays again without a new position. The age of a position SHALL be added only when the position is reported for a player that is Playing.

#### Scenario: Pause without a position report
- **WHEN** a player showing 2:10 is reported Paused without a new position and Playing again 30 s later
- **THEN** it shows 2:10 while paused and continues from 2:10

#### Scenario: Old position of a paused player
- **WHEN** a Paused player is loaded with position 90 and a timestamp of 10 minutes ago
- **THEN** it shows 1:30

### Requirement: Age of a reported position
The age of a reported position SHALL be the time from its timestamp to its arrival on the remote's clock, and never below 0. The core reports the timestamp on the remote's clock, so no other clock is taken into account. The age SHALL be 0 when the report has no usable timestamp. A new timestamp without a position SHALL apply to the position reported last.

#### Scenario: Player loaded in the middle of a track
- **WHEN** a Playing player is loaded with position 0 and a timestamp of 2 minutes ago
- **THEN** it shows 2:00 and continues from there

#### Scenario: Position without a timestamp
- **WHEN** a position arrives without a timestamp
- **THEN** it is shown as reported and advances from its arrival

#### Scenario: Timestamp in the future
- **WHEN** a position arrives with a timestamp 30 s ahead of the remote's clock
- **THEN** it is shown as reported and advances from its arrival

#### Scenario: Age beyond the duration
- **WHEN** a Playing player with a duration of 3 minutes is loaded with position 0 and a timestamp of 10 minutes ago
- **THEN** it shows 3:00

#### Scenario: Remote's clock set while playing
- **WHEN** the remote's clock is set 5 minutes forward while a player shows 1:00
- **THEN** it continues from 1:00

## MODIFIED Requirements

### Requirement: Media player states
A media player entity SHALL be in exactly one of the states Unavailable, Unknown, On, Off, Playing, Paused, Standby or Buffering, as reported by the core in the `state` attribute. A `state` value that is not one of these SHALL be mapped to Unknown. The state name shown to the user SHALL be translated and SHALL be refreshed 500 ms after the display language changes.

#### Scenario: Playback starts
- **WHEN** the core reports state `playing`
- **THEN** the player is listed among the running entities
- **AND** the media position advances with the time, capped at the media duration, until another state is reported

#### Scenario: Player turns off
- **WHEN** the core reports state `off`
- **THEN** duration, position, artwork, title, artist, album and media type are cleared, the player is removed from the running entities, and an artwork download still in flight is discarded

#### Scenario: Unknown state value
- **WHEN** the core reports a `state` value that is not known
- **THEN** the player adopts the state Unknown

### Requirement: Progress and seek
The progress area SHALL be shown when the entity has the `media_duration` and `media_position` features. On the tv layout it is shown whenever the state is not Off and, with a duration of 0, reads "Live" centred at 60 % opacity without a remaining time; on the other layouts it is hidden while the duration is 0. Times SHALL be formatted as m:ss, or h:mm:ss when there is at least one hour, with the remaining time prefixed by "-". The seek slider SHALL be enabled only with the `seek` feature, use 1 % steps and send `media_player.seek` with `media_position` = fraction × duration once the finger is released; the elapsed part is drawn in the artwork colour lightened three times. While the player plays, the position SHALL advance as "Shown position follows time" describes, refreshed once a second, and a new position SHALL only be announced to the screens when it changed, so a position that stands still — at the end of the media, or for content without a duration — does not redraw the screens every second.

#### Scenario: Seek by slider
- **WHEN** the user drags the slider to 50 % of a 200 s track and releases
- **THEN** `media_player.seek` with `media_position` 100 is sent

#### Scenario: Time formatting
- **WHEN** the position is 3 661 s
- **THEN** it is shown as "1:01:01"

#### Scenario: End of the media reached
- **WHEN** a playing track has reached its duration and the core reports nothing new
- **THEN** the position stays at the duration and is not announced again every second
