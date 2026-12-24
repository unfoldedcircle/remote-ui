## ADDED Requirements

### Requirement: A held button is decided by the receiving entity
What a held physical button or a held touch sends SHALL be decided by the entity that receives the command, in the same way on every screen: the entity's own screen, an activity and its UI pages, the activity bar and the media browser. The features the entity has at the press SHALL decide the whole press. A button with a long-press mapping SHALL send its short-press command once and is never held.

#### Scenario: Same button on two screens
- **WHEN** the user holds VOLUME_UP on the activity bar and then on the screen of the same media player
- **THEN** the media player gets the same commands both times

#### Scenario: Features change during a hold
- **WHEN** the features of a remote arrive while one of its buttons is held
- **THEN** the hold continues and ends as it started, and the next press follows the new features

### Requirement: Tap or hold
A tap-or-hold receiver is a remote or media player with the feature `press_and_hold`, and an IR remote (integration `uc.main`). A button of it SHALL send nothing on the press. Released before the first auto-repeat, the command SHALL be sent once, at the release.

#### Scenario: Tap
- **WHEN** the user briefly presses a button mapped to a command of a remote with the feature `press_and_hold`
- **THEN** the command is sent once, at the release

### Requirement: Buttons that repeat
A receiver that is not a tap-or-hold receiver SHALL get the command on the press. It SHALL repeat for VOLUME_UP/DOWN, DPAD_UP/DOWN/LEFT/RIGHT and CHANNEL_UP/DOWN only; every other button SHALL send its command once per press.

#### Scenario: Held button that doesn't repeat
- **WHEN** the user holds MUTE, PLAY, NEXT, DPAD_MIDDLE or a colour button whose command goes to an entity that is not a tap-or-hold receiver
- **THEN** the command is sent once, on the press, and nothing on the auto-repeats and the release

#### Scenario: Held button on a control screen
- **WHEN** the user holds DPAD_MIDDLE or POWER on the control screen of a button, switch or light
- **THEN** the command is sent once

### Requirement: Press and stop of a held command
A remote or media player SHALL get every repeat of a held command with `press` = true, and at the release `remote.stop_send` or `media_player.stop_send` with `command` = the held command, with or without the feature `press_and_hold`. A tap SHALL send neither.

#### Scenario: Held volume button without press_and_hold
- **WHEN** the user holds VOLUME_UP mapped to `media_player.volume_up` of a media player without the feature `press_and_hold`
- **THEN** `media_player.volume_up` is sent on the press, `media_player.volume_up {press: true}` on every auto-repeat, and `media_player.stop_send {command: "media_player.volume_up"}` on the release

### Requirement: A held button always ends
A held button whose release doesn't arrive SHALL be ended with its stop command: when its screen closes or stops taking the buttons, and at the latest at the next press of the same button, before that press is handled. A button that is down but has not repeated yet SHALL end without sending anything.

#### Scenario: Screen closes during a hold
- **WHEN** the screen of a remote closes while a mapped button is held
- **THEN** the stop command is sent, and a repeat or the release arriving later sends nothing

#### Scenario: Next press after a lost release
- **WHEN** the release of a held button was lost and the user presses the same button again
- **THEN** the stop command of the earlier hold is sent first, then the new press is handled

### Requirement: Power commands are always a tap
A power command SHALL be sent once per press on every button and every touch: never held, never repeated, without `press` and without a stop command. The POWER button SHALL send its command at its release; any other button SHALL send a power command as the tap of its receiver (see "Tap or hold").

#### Scenario: Power command on a colour button
- **WHEN** the user holds RED mapped to the simple command "POWER_TOGGLE" of an IR remote
- **THEN** "POWER_TOGGLE" is sent once, at the release

#### Scenario: Power command on a repeating button
- **WHEN** the user holds VOLUME_UP mapped to `media_player.toggle`
- **THEN** `media_player.toggle` is sent once and never repeated

### Requirement: What a power command is
A power command is `on`, `off` or `toggle` of a remote or media player (e.g. `remote.on`, `media_player.toggle`). A simple or single command SHALL be a power command as well when it is named `on`, `off` or `toggle` or has "power" in its name, in any letter case.

#### Scenario: Power command by its name
- **WHEN** a button is mapped to `remote.send` with params {command "Power_Toggle"}
- **THEN** it is a power command

## MODIFIED Requirements

### Requirement: Entity command request
Every command to an entity SHALL be sent as an `execute_entity_command` request with `entity_id`, `cmd_id` and, only when it is not empty, `params`. Commands issued by the UI's own entity controls SHALL use `<entity type>.<command>` in lower case (e.g. `light.toggle`, `media_player.play_pause`, `cover.stop`); voice assistant commands SHALL be sent without a type prefix (`voice_start`). A `cmd_id` and `params` taken from the configuration (button mappings, UI pages, sequences) SHALL be sent exactly as configured, never renamed, re-cased or completed; the only exceptions are the wrapping of a simple command of a remote into `remote.send` or `remote.send_cmd` described in the `remote-entity` capability and the repeats of a held button (see "Repeats of held buttons"). The UI's local command key used for tracking SHALL never be sent to the core.

#### Scenario: Switch toggled from its tile
- **WHEN** the user taps the icon of the tile of a switch with feature `toggle`
- **THEN** `execute_entity_command` is sent with `cmd_id` `switch.toggle` and no `params`

#### Scenario: Configured command with mixed case
- **WHEN** a button mapping has `cmd_id` `remote.send_cmd` with params `{command: "Menu"}`
- **THEN** exactly that `cmd_id` and those params are sent

### Requirement: Repeats of held buttons
The commands the UI builds itself for a held button or touch of a remote or media player, the repeats with `press` = true and the stop commands (see "Press and stop of a held command"), SHALL each be sent: never suppressed as a duplicate, never resent after a wakeup, and silent when they fail. A command from the configuration SHALL be an ordinary command also when it is sent again on an auto-repeat and when its params contain `repeat`: suppressed while an identical one is pending, resent around a wakeup and reported when it fails.

#### Scenario: Holding VOLUME_UP on an IR device
- **WHEN** the user holds a button mapped to the IR command "VOLUME_UP" of a remote whose dock is offline
- **THEN** every auto-repeat sends `remote.send` with `repeat` 4 and `press` true and none of the failing repeats raises a prompt

#### Scenario: Holding VOLUME_UP on a network receiver
- **WHEN** in an activity the user holds VOLUME_UP mapped to `media_player.volume_up` and the receiver answers slowly
- **THEN** every auto-repeat is sent with `press` true, also while the previous one is pending, and `media_player.stop_send` follows on the release

#### Scenario: Configured command with a repeat
- **WHEN** the user taps a page button configured as `remote.send {command: "VOL+", repeat: 10}` twice before the core has answered
- **THEN** the second tap is dropped, and a failure of the first one is shown like that of any other command
