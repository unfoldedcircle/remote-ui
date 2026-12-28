## MODIFIED Requirements

### Requirement: Input-to-command latency

The time from the input that triggers a command until its Core-API request is sent over the
WebSocket SHALL be 20 ms or less; this is the target to achieve, so the user never perceives the
remote as slow or sluggish. Which input counts depends on how the button repeats (`entity-commands`,
"A tap is sent at the release", "Commands that repeat"):

- the touch or the physical button press, for a command that is sent at the press;
- the release, for a command that is sent at the release: a tap or a held command that does not
  repeat, of a remote or a media player, and the short press of a key that also has a long-press
  action;
- the auto-repeat, for a repeat of a held button.

A change whose design cannot meet this target with the current architecture SHALL say so in its
design.

A control that turns repeated input into one value, such as the brightness, colour temperature,
target temperature and cover position keys, SHALL be exempt: it sends the value once the user
stops, after the shared coalescing delay, so that holding a key does not flood the core with
commands.

#### Scenario: Button press

- **WHEN** the user presses a physical button mapped to a command that is sent at the press, such as `light.toggle` or a sequence of an IR remote
- **THEN** the command request is sent within 20 ms of the press

#### Scenario: Key with a long-press action

- **WHEN** the user briefly presses a key that also has a long-press action
- **THEN** the short-press command is sent within 20 ms of the release

#### Scenario: Tap on a command of a remote or a media player

- **WHEN** the user briefly presses a button mapped to a simple command of a remote or to a command of a media player, with or without the feature `press_and_hold`
- **THEN** the command request is sent within 20 ms of the release

#### Scenario: Held command that does not repeat

- **WHEN** the user holds a button mapped to `media_player.mute_toggle` of a media player without the feature `press_and_hold` for 2 s
- **THEN** the command request is sent within 20 ms of the release

#### Scenario: Held command that repeats

- **WHEN** the user holds a button mapped to the simple command "VOLUME_UP" of a remote
- **THEN** each repeat is sent within 20 ms of its auto-repeat

#### Scenario: Repeated value change

- **WHEN** the user holds the brightness key and releases it
- **THEN** one command with the final value is sent after the coalescing delay
