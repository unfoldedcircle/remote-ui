## Context

- `Activity.qml` sends a media-player `short_press` mapping with `triggerCommand` in `pressed`
  and `pressed_repeat`, and shows the volume overlay for VOLUME_UP and VOLUME_DOWN. It has no
  `released` handler for media players.
- `ButtonNavigation` repeats a held button after 600 ms every 150 ms. A button with a long-press
  mapping calls `pressed` at its release and never repeats.
- `Remote::mappedButtonPressed / Repeated / Released` already hold the tap-and-hold rule of remote
  entities (`remote-button-press-and-hold`), covered by `testRemoteEntity`.
- Integration-API 0.22.0: a held button of a media player with `press_and_hold` is sent only in the
  press-and-hold mode, never as a plain command first. The command is not repeated by the Remote,
  the requests only keep the hold alive; a driver ends it after 300 ms without a request.

## Goals / Non-Goals

**Goals:**

- A driver's media player with `press_and_hold` gets a tap or one held key from a physical button
  in an activity, never a tap followed by a hold.
- Nothing changes for a media player without the feature.

**Non-Goals:**

- The on-screen controls of the detail screen and the media widget of an activity page: play and
  pause, next, previous, seek, shuffle, repeat, browse and sources have no held function.
- Key-down at the press and key-up at the release: native key repeat (#69).

## Decisions

### D1 - The rule lives in the media-player entity

`MediaPlayer` gets the three `mappedButton*` methods with the signatures of `Remote`.
`Activity.qml` calls them for every media player, also without the feature, where they send what
`triggerCommand` sent: the command at the press and at every auto-repeat, nothing at the release.

- *Alternative: a shared base class or helper for `Remote` and `MediaPlayer`.* The two rules
  differ in what is held and what is sent (`remote.send` with `repeat`, the IR gate, the legacy
  stop of a simple command). Two small functions are clearer than one with switches.
- *Alternative: the rule in QML.* Against ADR 0012, and not testable.

### D2 - What is held

A command is held if the entity has `press_and_hold`, the mapping has no `params`, and the
`cmd_id` is not `media_player.on`, `media_player.off` or `media_player.toggle`. This covers the
entity commands without parameters and the simple commands, as the Integration-API specifies.

- A command that needs params but is mapped without them is invalid already and not special-cased.

### D3 - What is sent

| Event | Held command, no long-press mapping | Every other mapping |
|---|---|---|
| Press | nothing | `cmd_id` with `params` |
| Auto-repeat | `cmd_id` with `press: true` | `cmd_id` with `params` |
| Release before the first auto-repeat | `cmd_id` with `params` | nothing |
| Release after an auto-repeat | `media_player.stop_send {command: cmd_id}` | nothing |

- `command` is the mapped `cmd_id` (`media_player.cursor_up`, or the simple command). The core
  converts it to the driver's identifier.
- No `repeat` param: media-player commands never had one, and the mode is behind a feature.
- A release only stops a button that sent a repeat (`m_heldButtons`), so a lost release can't
  leave a stale state behind: the next press clears it.

### D4 - The UI gates on the feature

Unlike for remotes, the UI only sends `press` and `stop_send` to an entity with the feature. A
core before this change forwards media-player params untouched, and would hand them to drivers
that don't know them.

### D5 - The detail screen asks the entity for its button commands

The five detail screens map the buttons by feature in QML and call a method per command
(`cursorUp()`). For a media player with the feature, the handlers of the buttons that can be
held are replaced with the `mappedButton*` calls. This is done once, in the new component
`media_player/PressAndHoldButtons.qml`, which every screen calls at the end of its own button
setup. The `cmd_id` of a button comes from `MediaPlayer::screenButtonCommand(button)`, which
repeats the feature rules of the screens in C++ where they are tested.

- A media player without the feature keeps its handlers: one command per press, no auto-repeat.
- DPAD_MIDDLE with `context_menu` has a long-press action, so it is passed as `hasLongPress` and
  is never held, like a button with a long-press mapping in an activity.
- *Alternative: move the whole button mapping of the screens to C++.* A larger refactoring of
  five files for no change in behaviour.

### D6 - The touch hold is the one of the remote entity

`MediaPlayer` gets `touchPressed`, `touchReleased`, `touchCanceled`, `cancelTouch` and
`touchHoldStarted` with the behaviour and constants of `Remote` (`touch-button-hold`), so
`ButtonIcon.qml` needs no change: `Activity.qml` passes a media player as `holdEntity` too. A
touch that is held calls `mappedButtonRepeated` and ends with `mappedButtonReleased`.

- The state machine is copied from `Remote`, not shared. A common helper would mean reworking the
  tested remote code in the same change; worth doing with native key repeat (#69).

## Risks / Trade-offs

- [The tap is sent at the release, later than today] -> only for media players that opt in; the
  press duration of a tap is about 100 ms. `platform-constraints` is extended for it.
- [A driver announces the feature but ignores `press`] -> a held button does nothing. The
  Integration-API makes the hold the driver's job.
- [The volume overlay shows at the press while the command waits for the release] -> the overlay
  reflects the entity's volume attribute, which follows the command.
- [The release is lost, e.g. the activity screen closes while a button is held] -> no
  `stop_send`; the driver's 300 ms timeout ends the hold.

## Migration Plan

None. UI and core ship together; with an older core the feature is never announced.

## Open Questions

None.
