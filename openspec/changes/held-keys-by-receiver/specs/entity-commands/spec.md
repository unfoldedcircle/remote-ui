## ADDED Requirements

### Requirement: A held button is decided by the receiving entity
What a held physical button or a held touch sends SHALL be decided by the entity that receives the command, in the same way on every screen: the entity's own screen, an activity and its UI pages, the activity bar and the media browser. The features the entity has at the press SHALL decide the whole press. A button with a long-press mapping SHALL send its short-press command once and is never held.

#### Scenario: Same button on two screens
- **WHEN** the user holds VOLUME_UP on the activity bar and then on the screen of the same media player
- **THEN** the media player gets the same commands both times

#### Scenario: Features change during a hold
- **WHEN** the features of a remote arrive while one of its buttons is held
- **THEN** the hold continues and ends as it started, and the next press follows the new features

### Requirement: A tap is sent at the release
A button of a remote or media player SHALL send nothing on the press. Released before the first auto-repeat, the command SHALL be sent once, at the release. A held command that doesn't repeat SHALL be sent once, at the release. The only exception is an entity command of an IR remote (see `remote-entity`).

#### Scenario: Tap
- **WHEN** the user briefly presses a button mapped to a command of a media player, with or without the feature `press_and_hold`
- **THEN** the command is sent once, at the release

### Requirement: Commands that repeat
Whether a held button or touch repeats SHALL depend on the command and its receiver, never on the button. A command with its own params, a sequence and a power command SHALL never repeat. A remote or media player with the feature `press_and_hold`, and an IR remote (integration `uc.main`), SHALL get the repeats of every other command. Any other remote or media player takes a repeat as one more press, so a single-press command (see "Single-press commands") SHALL NOT repeat for it.

#### Scenario: Volume on another button
- **WHEN** the user holds RED mapped to `media_player.volume_up` of a media player without the feature `press_and_hold`
- **THEN** `media_player.volume_up` repeats

#### Scenario: Fast-forward
- **WHEN** the user holds NEXT mapped to `media_player.fast_forward` of a media player without the feature `press_and_hold`
- **THEN** `media_player.fast_forward` repeats

#### Scenario: Single-press command on a volume button
- **WHEN** the user holds VOLUME_UP mapped to `media_player.mute_toggle` of a media player without the feature `press_and_hold`
- **THEN** `media_player.mute_toggle` is sent once, at the release

#### Scenario: HOME with press_and_hold
- **WHEN** the user holds HOME mapped to the simple command "HOME" of a remote with the feature `press_and_hold`
- **THEN** "HOME" is sent with `press` = true on every auto-repeat, and the stop command on the release

#### Scenario: Touch and button
- **WHEN** the user holds a page button and then a physical button with the same command
- **THEN** both send the same commands

### Requirement: Single-press commands
A command SHALL be a single-press command by its name, in any letter case and without the prefix `media_player.`: when it contains `POWER`, `MUTE` or `TOGGLE`, starts with `APP_`, `INPUT_`, `MODE_` or `DIGIT_`, ends with `_LONG`, or is listed in "Names of single-press commands". Every other name SHALL NOT be a single-press command. The Bluetooth key names of the core's own Bluetooth remotes follow "Bluetooth keys that repeat" instead.

#### Scenario: Name pattern
- **WHEN** the user holds a button mapped to the simple command "VOL_MUTE" of a remote without the feature `press_and_hold`
- **THEN** it is sent once, at the release

#### Scenario: Any other simple command
- **WHEN** the user holds a button mapped to the simple command "VOL_UP_FINE" of a remote without the feature `press_and_hold`
- **THEN** it repeats

### Requirement: Names of single-press commands
These names SHALL be single-press commands: `PLAY_PAUSE`, `PLAY`, `PAUSE`, `STOP`, `NEXT`, `PREVIOUS`, `RECORD`, `MY_RECORDINGS`, `LIVE`, `EJECT`, `OPEN_CLOSE`, `AUDIO_TRACK`, `SUBTITLE`, `CLEAR_PLAYLIST`, `CURSOR_ENTER`, `ENTER`, `OK`, `SELECT`, `HOME`, `BACK`, `EXIT`, `MENU`, `CONTEXT_MENU`, `GUIDE`, `INFO`, `SETTINGS`, and `RED`, `GREEN`, `YELLOW`, `BLUE` with and without the prefix `FUNCTION_`.

#### Scenario: Same name, same behaviour
- **WHEN** the user holds a button mapped to the simple command "PLAY_PAUSE" and one mapped to `media_player.play_pause`, both of a media player without the feature `press_and_hold`
- **THEN** each command is sent once, at the release

### Requirement: Bluetooth keys that repeat
A command of a Bluetooth remote of the core (integration `uc_bt.main`) whose name starts with `KEY_`, `KEYPAD_`, `CONSUMER_` or `SYSTEM_` SHALL be a single-press command, unless it is listed in "Names of Bluetooth keys that repeat". The remotes of integrations SHALL NOT be affected: they use such prefixes for names of their own.

#### Scenario: Enter key of a Bluetooth remote
- **WHEN** the user holds DPAD_MIDDLE mapped to "KEY_RETURN" of a Bluetooth remote
- **THEN** "KEY_RETURN" is sent once, at the release

#### Scenario: Volume of a Bluetooth remote
- **WHEN** the user holds VOLUME_UP mapped to "CONSUMER_VOLUME_INCREMENT" of a Bluetooth remote
- **THEN** it repeats

#### Scenario: Same prefix in an integration
- **WHEN** the user holds VOLUME_UP mapped to the simple command "KEY_VOLUP" of an integration's remote without the feature `press_and_hold`
- **THEN** it repeats

### Requirement: Names of Bluetooth keys that repeat
These Bluetooth keys SHALL repeat: `CONSUMER_VOLUME_` and `CONSUMER_CHANNEL_` with `INCREMENT` and `DECREMENT`, `KEY_VOLUME_`, `KEY_MEDIA_VOLUME_` and `KEY_PAGE_` with `UP` and `DOWN`, `KEY_UP_ARROW`, `KEY_DOWN_ARROW`, `KEY_LEFT_ARROW`, `KEY_RIGHT_ARROW`, `CONSUMER_MENU_` with `UP`, `DOWN`, `LEFT` and `RIGHT`, `CONSUMER_FAST_FORWARD`, `CONSUMER_REWIND` and `KEY_BACKSPACE`.

#### Scenario: Arrow key
- **WHEN** the user holds DPAD_DOWN mapped to "KEY_DOWN_ARROW" of a Bluetooth remote
- **THEN** it repeats

### Requirement: Buttons that repeat for other entities
An entity that is neither a remote nor a media player SHALL get the command on the press. It SHALL repeat for VOLUME_UP/DOWN, DPAD_UP/DOWN/LEFT/RIGHT and CHANNEL_UP/DOWN only; every other button SHALL send its command once per press.

#### Scenario: Held button on a control screen
- **WHEN** the user holds DPAD_MIDDLE or POWER on the control screen of a button, switch or light
- **THEN** the command is sent once

### Requirement: Press and stop of a held command
A remote or media player SHALL get every repeat of a held command with `press` = true, and at the release `remote.stop_send` or `media_player.stop_send` with `command` = the held command, with or without the feature `press_and_hold`. A tap SHALL send neither.

#### Scenario: Held volume button without press_and_hold
- **WHEN** the user holds VOLUME_UP mapped to `media_player.volume_up` of a media player without the feature `press_and_hold`
- **THEN** nothing is sent on the press, `media_player.volume_up {press: true}` on the auto-repeats, and `media_player.stop_send {command: "media_player.volume_up"}` on the release

### Requirement: A held button always ends
A held button whose release doesn't arrive SHALL be ended with its stop command: when its screen closes or stops taking the buttons, and at the latest at the next press of the same button, before that press is handled. A button that is down but has not repeated yet SHALL end without sending anything.

#### Scenario: Screen closes during a hold
- **WHEN** the screen of a remote closes while a mapped button is held
- **THEN** the stop command is sent, and a repeat or the release arriving later sends nothing

#### Scenario: Next press after a lost release
- **WHEN** the release of a held button was lost and the user presses the same button again
- **THEN** the stop command of the earlier hold is sent first, then the new press is handled

### Requirement: Power commands are always a tap
A power command SHALL be sent once per press on every button and every touch: never held, never repeated, without `press` and without a stop command. It SHALL be sent at the release. The POWER button SHALL never repeat, whatever its command.

#### Scenario: Power command on a colour button
- **WHEN** the user holds RED mapped to the simple command "POWER_TOGGLE" of an IR remote
- **THEN** "POWER_TOGGLE" is sent once, at the release

#### Scenario: Power command on a repeating button
- **WHEN** the user holds VOLUME_UP mapped to `media_player.toggle`
- **THEN** `media_player.toggle` is sent once, at the release, and never repeated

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
The commands the UI builds itself for a held button or touch of a remote or media player, the repeats with `press` = true and the stop commands (see "Press and stop of a held command"), SHALL each be sent: never suppressed as a duplicate, never resent after a wakeup, and silent when they fail. One exception: a repeat for a media player without the feature `press_and_hold` SHALL be dropped while the same command of that media player is still pending, with or without `press`; its stop command SHALL always be sent. A command from the configuration SHALL be an ordinary command also when it is sent again on an auto-repeat and when its params contain `repeat`: suppressed while an identical one is pending, resent around a wakeup and reported when it fails.

#### Scenario: Holding VOLUME_UP on an IR device
- **WHEN** the user holds a button mapped to the IR command "VOLUME_UP" of a remote whose dock is offline
- **THEN** every auto-repeat sends `remote.send` with `repeat` 4 and `press` true and none of the failing repeats raises a prompt

#### Scenario: Holding VOLUME_UP on a network receiver
- **WHEN** in an activity the user holds VOLUME_UP mapped to `media_player.volume_up` and the receiver, without the feature `press_and_hold`, answers slowly
- **THEN** an auto-repeat is dropped while the previous one is pending, the next one after the answer is sent with `press` true, and `media_player.stop_send` follows on the release

#### Scenario: Slow media player with press_and_hold
- **WHEN** the user holds that button and the receiver has the feature `press_and_hold`
- **THEN** every auto-repeat is sent, because the driver ends a hold it gets no repeats for

#### Scenario: Slow remote
- **WHEN** the user holds a button mapped to a simple command of a remote that answers slowly
- **THEN** every auto-repeat is sent

#### Scenario: Configured command with a repeat
- **WHEN** the user taps a page button configured as `remote.send {command: "VOL+", repeat: 10}` twice before the core has answered
- **THEN** the second tap is dropped, and a failure of the first one is shown like that of any other command
