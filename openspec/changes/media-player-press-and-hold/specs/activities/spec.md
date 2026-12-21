## MODIFIED Requirements

### Requirement: Physical button mapping in an activity
The activity's `button_mapping` SHALL be applied while its screen is open. A `short_press` mapping SHALL send `cmd_id` with `params` to its entity on press and on every auto-repeat, except where a tap-and-hold rule of a remote entity applies (see "Tap and hold of an IR remote's simple command" and "Tap and hold of a press-and-hold remote's command" in `remote-entity`); a `long_press` mapping on a long press. For a media player mapped to VOLUME_UP or VOLUME_DOWN with the volume-up/down feature the volume overlay SHALL be shown as well. For a media player with the feature `press_and_hold`, a `short_press` mapping without `params` and without a `long_press` mapping, other than `media_player.on`, `media_player.off` and `media_player.toggle`, SHALL send nothing on the press: released before the first auto-repeat it SHALL send `cmd_id` once at the release; held, every auto-repeat SHALL send `cmd_id` with `press` = true and the release SHALL send `media_player.stop_send` with `command` = cmd_id. For a remote entity with a `cmd_id` that does not contain "remote." (a simple command), each auto-repeat SHALL send `remote.send` with `command` = cmd_id, `repeat` = 4 and `press` = true, and the release SHALL send `remote.stop_send` with `command` = cmd_id; a `cmd_id` containing "remote." SHALL be repeated verbatim without a stop command, unless it is a single command of a press-and-hold remote. A VOICE mapping SHALL be skipped when the activity or the remote has a voice assistant configured. Unmapped keys keep their defaults: DPAD_LEFT/RIGHT page, POWER turns off, VOICE long press starts the voice assistant. A `button_mapping` update from the core SHALL be applied live. A mapping whose target entity is Unavailable SHALL NOT send its command; the refusal names that entity, as specified in `entity-commands`. While the activity itself is Unavailable its whole button mapping SHALL be inactive and BACK and HOME SHALL close the activity screen (see `entity-detail-controls`).

#### Scenario: Mapped button pressed
- **WHEN** the user presses a button whose short press is mapped to a light's `light.toggle`
- **THEN** `light.toggle` is sent to that light

#### Scenario: Held button on an IR command
- **WHEN** the user holds a button mapped to the simple command "VOL+" of an IR remote
- **THEN** nothing is sent on the press, `remote.send {command: "VOL+", repeat: 4, press: true}` is sent per repeat and `remote.stop_send {command: "VOL+"}` on release

#### Scenario: Held button on a press-and-hold remote
- **WHEN** the user holds a button mapped to the simple command "OK" of an integration's remote with the feature `press_and_hold`
- **THEN** nothing is sent on the press, `remote.send {command: "OK", repeat: 4, press: true}` is sent per repeat and `remote.stop_send {command: "OK"}` on release

#### Scenario: Tap on a press-and-hold media player
- **WHEN** the user briefly presses a button mapped to `media_player.cursor_up` of a media player with the feature `press_and_hold` and releases it before the first auto-repeat
- **THEN** nothing is sent on the press and `media_player.cursor_up` is sent once at the release

#### Scenario: Held button on a press-and-hold media player
- **WHEN** the user holds a button mapped to `media_player.cursor_up` of a media player with the feature `press_and_hold`
- **THEN** nothing is sent on the press, `media_player.cursor_up {press: true}` is sent per repeat and `media_player.stop_send {command: "media_player.cursor_up"}` on release

#### Scenario: Held button on a media player without press_and_hold
- **WHEN** the user holds a button mapped to `media_player.cursor_up` of a media player without the feature `press_and_hold`
- **THEN** `media_player.cursor_up` is sent on the press and on every auto-repeat, and nothing on release

#### Scenario: Power command of a press-and-hold media player
- **WHEN** the user holds a button mapped to `media_player.toggle` of a media player with the feature `press_and_hold`
- **THEN** `media_player.toggle` is sent on the press and on every auto-repeat, without `press` and without a stop command

#### Scenario: Mapped device is unavailable
- **WHEN** the user presses a mapped button while the remote is awake and the mapped receiver is Unavailable
- **THEN** no command is sent and the notification "<name> is unavailable" names the receiver

#### Scenario: Activity itself is unavailable
- **WHEN** the activity whose screen is open becomes Unavailable and a mapped button is pressed
- **THEN** nothing is sent, and BACK or HOME closes the activity screen

### Requirement: Holding a page button of a remote
A text or icon item of an activity page whose command goes to a remote entity SHALL behave on a long touch like the remote's own page buttons ("Holding a page button", "Cancelled page button touch", "Page button commands that don't repeat" and "A touch hold always ends" in `remote-entity`). A text or icon item whose command goes to a media player with the feature `press_and_hold`, has no `params` and is not `media_player.on`, `media_player.off` or `media_player.toggle` SHALL, on a long touch, send its command with `press` = true 600 ms after the touch-down and every 150 ms after, and `media_player.stop_send` with `command` = cmd_id when the finger is lifted; a hold SHALL end at the latest after 30 s, and when the touch is cancelled or touch input is discarded. A short touch SHALL send the command once at the release. Items of other entities, and of a media player without the feature, SHALL send their command once, at the release.

#### Scenario: Volume button of an IR remote held
- **WHEN** the user keeps the finger on an activity item that sends the simple command "VOLUME_UP" to an IR remote for 1 s
- **THEN** `remote.send {command "VOLUME_UP", repeat 4, press true}` is sent at 600 ms and every 150 ms after, and `remote.stop_send {command "VOLUME_UP"}` when the finger is lifted

#### Scenario: Item of a media player held
- **WHEN** the user keeps the finger on an activity item that sends `media_player.volume_up` to a media player without the feature `press_and_hold` for 1 s
- **THEN** `media_player.volume_up` is sent once, at the release

#### Scenario: Item of a press-and-hold media player held
- **WHEN** the user keeps the finger on an activity item that sends `media_player.volume_up` to a media player with the feature `press_and_hold` for 1 s
- **THEN** `media_player.volume_up {press: true}` is sent at 600 ms and every 150 ms after, and `media_player.stop_send {command: "media_player.volume_up"}` when the finger is lifted, and no command without `press`

#### Scenario: Short touch on a remote item
- **WHEN** the user touches an activity item that sends the simple command "MENU" to a remote and lifts the finger after 200 ms
- **THEN** "MENU" with the item's `params` is sent once at the release, as today
