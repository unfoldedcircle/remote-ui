## ADDED Requirements

### Requirement: Send command of a simple command
A simple command (a `cmd_id` without "remote.") that the UI wraps into an entity command, on a tapped page button and for a held button or touch, SHALL use `remote.send` for a remote with the feature `send` and `remote.send_cmd` for every other remote. While the features of a remote have not been loaded yet, an IR remote (integration `uc.main`) SHALL be taken as having `send`.

#### Scenario: Page button of a Bluetooth remote
- **WHEN** the user taps a page button with the simple command "MENU" of a Bluetooth remote, which has the feature `send_cmd`
- **THEN** `remote.send_cmd {command: "MENU"}` is sent

#### Scenario: Page button of an IR remote
- **WHEN** the user taps a page button with the simple command "MENU" of an IR remote
- **THEN** `remote.send {command: "MENU"}` is sent

## MODIFIED Requirements

### Requirement: Tap and hold of an IR remote's simple command
For an IR remote (integration `uc.main`), a button whose short press is a simple command and that has no long-press mapping SHALL send nothing on the press. Released before its first auto-repeat, it SHALL send the simple command once, at the release, and no `remote.stop_send`. Held, the first auto-repeat SHALL start the continuous IR repeat; the repeats and the release SHALL be sent as for other remotes. This applies on the remote's screen and in an activity.

#### Scenario: Tap on an IR remote
- **WHEN** the user briefly presses a button whose short press is the simple command "NEXT" of an IR remote and releases it before the first auto-repeat
- **THEN** nothing is sent on the press, "NEXT" is sent once on the release, and no `remote.stop_send` is sent

#### Scenario: Hold on an IR remote
- **WHEN** the user holds that button past the first auto-repeat and then releases it
- **THEN** nothing is sent on the press, `remote.send {command "NEXT", repeat 4, press true}` is sent on every auto-repeat, `remote.stop_send {command "NEXT"}` is sent on the release, and "NEXT" is never sent alone

#### Scenario: Next press after a lost release
- **WHEN** the release of the held button never arrived and the user taps the same button again
- **THEN** `remote.stop_send {command "NEXT"}` ends the earlier hold on the press, and "NEXT" is sent once on the release

#### Scenario: IR remote button with a long-press mapping
- **WHEN** a button of an IR remote has a short press with a simple command and a long-press mapping
- **THEN** it behaves as specified in "Physical button mapping on the remote's screen" and in the `activities` button mapping

#### Scenario: Any command name
- **WHEN** the user holds a button whose short press is the simple command "HOME" of an IR remote
- **THEN** it is held like any other command: the single-press commands of `entity-commands` don't apply to an IR remote

#### Scenario: Entity command on an IR remote
- **WHEN** the short press of a button of an IR remote is a `cmd_id` containing "remote.", such as `remote.send_cmd`
- **THEN** it is sent on the press, unless it is a power command, and only VOLUME_UP/DOWN, DPAD_UP/DOWN/LEFT/RIGHT and CHANNEL_UP/DOWN repeat it

### Requirement: Tap and hold of a press-and-hold remote's command
For a remote entity with the feature `press_and_hold`, a button whose short press is a single command and that has no long-press mapping SHALL send nothing on the press. Released before its first auto-repeat, it SHALL send its command once, as configured, at the release. Held, every auto-repeat SHALL send the send command of the remote (see "Send command of a simple command") with `command`, `repeat` = 4 and `press` = true, and the release SHALL send `remote.stop_send` with that `command`. This applies on the remote's screen and in an activity.

#### Scenario: Tap on a press-and-hold remote
- **WHEN** the user briefly presses a button whose short press is the simple command "OK" of an integration's remote with the feature `press_and_hold` and releases it before the first auto-repeat
- **THEN** nothing is sent on the press, "OK" is sent once on the release, and no `remote.stop_send` is sent

#### Scenario: Hold on a press-and-hold remote
- **WHEN** the user holds that button past the first auto-repeat and then releases it
- **THEN** nothing is sent on the press, `remote.send_cmd {command "OK", repeat 4, press true}` is sent on every auto-repeat, `remote.stop_send {command "OK"}` is sent on the release, and "OK" is never sent alone

#### Scenario: Button with a long-press mapping
- **WHEN** a button of that remote has a short press with a simple command and a long-press mapping
- **THEN** it behaves as specified in "Physical button mapping on the remote's screen" and in the `activities` button mapping

#### Scenario: Integration remote without the feature
- **WHEN** the user taps or holds a button whose short press is a simple command of an integration's remote without the feature `press_and_hold`
- **THEN** a tap sends the simple command once at the release, and a hold sends its repeats and a stop as specified in "Commands that repeat" (`entity-commands`)

### Requirement: Single command of a press-and-hold remote
A single command SHALL be a simple command, or a `remote.send` or `remote.send_cmd` whose only param is `command`. When it repeats (see "Commands that repeat" in `entity-commands`), it SHALL be held by that command. Every other command SHALL be sent once at the release, as configured and without a stop command. An IR remote is excepted: it gets every `cmd_id` containing "remote." that is not a power command on the press, a repeating button repeats it, and any other button sends it once.

#### Scenario: Single entity command
- **WHEN** the short press of a button of a remote with the features `send_cmd` and `press_and_hold` is `remote.send_cmd` with params {command "MENU"} and nothing else
- **THEN** a tap sends `remote.send_cmd {command "MENU"}` once at the release, and a hold sends `remote.send_cmd {command "MENU", repeat 4, press true}` on every auto-repeat and `remote.stop_send {command "MENU"}` on the release

#### Scenario: Entity command with its own params
- **WHEN** the short press of a button of a remote that is not an IR remote is `remote.send_cmd` with params {command "MENU", repeat 2}, or `remote.send_cmd_sequence`, and the user holds the button
- **THEN** it is sent once, at the release

### Requirement: Physical button mapping on the remote's screen
While the remote's screen is open, every entry of `button_mapping` SHALL be applied to the named physical button. A `short_press` mapping SHALL send its `cmd_id` with `params`, and a held button its repeats and its stop command, as specified in "A held button is decided by the receiving entity" and "Power commands are always a tap" in `entity-commands`: a repeat is the send command of the remote (see "Send command of a simple command") with `command`, `repeat` = 4 and `press` = true, the stop is `remote.stop_send` with `command`. A `long_press` mapping SHALL send its `cmd_id` with `params` once the button has been held for 800 ms; releasing before that SHALL send the short-press command once instead, without a stop command, and a button with a long-press mapping SHALL NOT auto-repeat. A mapping for BACK, HOME, DPAD_LEFT or DPAD_RIGHT replaces the default close or page-switch behaviour of that button.

#### Scenario: Held simple command
- **WHEN** the user holds VOLUME_UP mapped to the simple command "VOL+" of a Bluetooth remote, or of an integration's remote without the feature `press_and_hold`
- **THEN** nothing is sent on the press, `remote.send_cmd {command "VOL+", repeat 4, press true}` on every auto-repeat, and `remote.stop_send {command "VOL+"}` on release

#### Scenario: Tapped simple command
- **WHEN** the user briefly presses that button
- **THEN** "VOL+" is sent once at the release, and no `remote.stop_send`

#### Scenario: Held enter key
- **WHEN** the user holds DPAD_MIDDLE mapped to the simple command "CURSOR_ENTER" of a remote without the feature `press_and_hold` that is not an IR remote
- **THEN** "CURSOR_ENTER" is sent once at the release and nothing else

#### Scenario: Short and long press on one button
- **WHEN** a button has both a short-press and a long-press mapping and is released after 300 ms
- **THEN** only the short-press command is sent; held for 800 ms only the long-press command is sent

#### Scenario: Volume keeps going after release
- **WHEN** the button is released
- **THEN** the release is delivered at most 150 ms later so that `remote.stop_send` stops a repeating IR command

### Requirement: Tapping a page button
Tapping a page button SHALL send its `command`: when `cmd_id` does not contain "remote." (a simple IR command name) the entity receives its send command (see "Send command of a simple command") with `command` = cmd_id; otherwise `cmd_id` is sent verbatim with its `params` (an empty object when absent). Holding a page button is specified in "Holding a page button".

#### Scenario: Simple command
- **WHEN** the user taps a button of an IR remote whose command is "VOLUME_UP"
- **THEN** `remote.send` with `command` "VOLUME_UP" is sent

#### Scenario: Entity command
- **WHEN** the user taps a button whose command is `remote.send_cmd` with params {command "MENU", repeat 2}
- **THEN** `remote.send_cmd` is sent with those params unchanged

### Requirement: Holding a page button
A page button whose command repeats SHALL repeat while the finger stays on it, like a physical button with that simple command and without a long-press mapping. Nothing SHALL be sent at the touch-down. Lifted within 600 ms, the tap SHALL be sent as in "Tapping a page button". Otherwise the hold SHALL start 600 ms after the touch-down with a haptic click, repeat every 150 ms and end when the finger is lifted. A held button SHALL NOT turn into a page swipe.

#### Scenario: Short touch
- **WHEN** the user touches a button of an IR remote whose command is the simple command "VOLUME_UP" and lifts the finger after 300 ms
- **THEN** nothing is sent at the touch-down and `remote.send {command "VOLUME_UP"}` is sent once at the release, as today

#### Scenario: Long touch on an IR remote
- **WHEN** the user keeps the finger on a button of an IR remote whose command is the simple command "NEXT" for 1 s
- **THEN** a haptic click comes at 600 ms, `remote.send {command "NEXT", repeat 4, press true}` is sent at 600 ms and every 150 ms after, `remote.stop_send` is sent when the finger is lifted, and "NEXT" is never sent alone

#### Scenario: Long touch on an integration remote
- **WHEN** the user keeps the finger on a button of an integration's remote whose command is the simple command "VOLUME_UP" for 1 s
- **THEN** nothing is sent before 600 ms, then `remote.send_cmd {command "VOLUME_UP", repeat 4, press true}` at the times of an IR remote and the same `remote.stop_send`

#### Scenario: Long touch on a single entity command
- **WHEN** the user keeps the finger on a button of a remote with the feature `send_cmd` whose command is `remote.send_cmd` with params {command "CURSOR_UP"} and nothing else, for 1 s
- **THEN** it is held like the simple command "CURSOR_UP": `remote.send_cmd {command "CURSOR_UP", repeat 4, press true}` from 600 ms on, and `remote.stop_send` when the finger is lifted

#### Scenario: Finger drifts during a hold
- **WHEN** a hold has started on a remote with several pages and the finger moves sideways
- **THEN** the page doesn't swipe and the hold continues until the finger is lifted

#### Scenario: Finger lifted outside the button after a hold
- **WHEN** a hold has started and the finger slides off the button before it is lifted
- **THEN** the hold ends with `remote.stop_send` when the finger is lifted, and no tap is sent

### Requirement: Page button commands that don't repeat
Only a simple command, or a `remote.send` or `remote.send_cmd` whose only param is `command`, SHALL repeat on a held page button, if it repeats for this remote (see "Commands that repeat" in `entity-commands`). Every other command (sequences, `remote.on` / `off` / `toggle`, commands with their own params) and every power command SHALL send its single tap at the release, however long the finger stays down. A power command is named `on`, `off` or `toggle`, or has "power" in its name, in any letter case.

#### Scenario: Power toggle held
- **WHEN** the user keeps the finger on a button of an IR remote whose command is the simple command "POWER_TOGGLE" for 2 s
- **THEN** no repeat is sent and `remote.send {command "POWER_TOGGLE"}` is sent once at the release

#### Scenario: Power command inside an entity command
- **WHEN** the user keeps the finger on a button whose command is `remote.send_cmd` with params {command "KEY_POWER"} for 2 s
- **THEN** it is sent once at the release

#### Scenario: Single-press command held
- **WHEN** the user keeps the finger on a button whose command is the simple command "HOME" of a remote without the feature `press_and_hold` that is not an IR remote, for 2 s
- **THEN** no repeat is sent and `remote.send_cmd {command "HOME"}` is sent once at the release

#### Scenario: Sequence held
- **WHEN** the user keeps the finger on a button whose command is `remote.send_sequence` for 2 s
- **THEN** the sequence is sent once at the release

#### Scenario: Entity command with its own params held
- **WHEN** the user keeps the finger on a button whose command is `remote.send_cmd` with params {command "MENU", repeat 2} for 2 s
- **THEN** it is sent once at the release

#### Scenario: Toggle inside an entity command
- **WHEN** the user keeps the finger on a button whose command is `remote.send` with params {command "TOGGLE"} for 2 s
- **THEN** it is sent once at the release

### Requirement: Command sending, deduplication and repeats
A command SHALL NOT be sent again while an identical command (same entity, command and params) is still pending; the repeats and the stop command the UI builds for a held button or touch are exempt and every occurrence is sent, while a configured command is not exempt, also when it carries a `repeat` parameter. A pending command SHALL show the entity's spinner after 200 ms. A command issued while the remote is waking up SHALL be resent every 500 ms until it succeeds or the resume window closes, except those repeats and stop commands, which are never resent.

#### Scenario: Double tap on the same page button
- **WHEN** the user taps a page button twice before the core has answered the first command
- **THEN** the second tap is ignored

#### Scenario: Repeat during wakeup
- **WHEN** a held-button repeat fails while the remote is waking up
- **THEN** it is dropped without a retry or a prompt

### Requirement: Command failures
A command answered with 408 (10 s without response) or 503 (not connected) SHALL show the notification "<name> is not responding" / "The command did not reach the device. Would you like to try again?" with a "Try again" action that sends it exactly once more. Any other error SHALL show "Error sending the command" / "<name> is not responding. Error code: <code>". A failed repeat or stop command of a held button or touch SHALL be dropped silently.

#### Scenario: Dock offline
- **WHEN** the core answers a page button's command with 503
- **THEN** the "Try again" notification is shown, and tapping it resends the command once
