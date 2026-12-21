## Why

A held physical button mapped to a media-player command is sent as a series of identical
commands, one at the press and one per auto-repeat. A driver can't tell a held button from fast
single presses, and it never learns that the button was released. Media players are mostly TVs,
receivers and streaming devices, where a held key has its own meaning: the volume ramps, the
cursor moves on, a long press of the enter key opens a context menu.

Remote entities got a held state with `remote-button-press-and-hold`
([#127](https://github.com/unfoldedcircle/remote-ui/issues/127)). Integration-API 0.22.0
([core-api#127](https://github.com/unfoldedcircle/core-api/pull/127)) specifies the same mode for
media players: an entity with the feature `press_and_hold` gets its command with `press: true`
while a button is held and `stop_send` with the command at the release.

This is a further intermediate step to native key repeat
([#69](https://github.com/unfoldedcircle/remote-ui/issues/69)).

## What Changes

- **Tap and hold for press-and-hold media players in an activity.** For a media-player entity with
  the feature `press_and_hold`, a physical button without a long-press mapping whose short press
  is a command without params:
  - the press sends nothing;
  - released before the first auto-repeat, the command is sent once, as configured (a tap);
  - held, every auto-repeat sends the command with `press: true`, and the release sends
    `media_player.stop_send` with `command` = the mapped `cmd_id`.
- **Not held:** `media_player.on`, `media_player.off` and `media_player.toggle`, a command with
  params, and a button with a long-press mapping. They are sent as before.
- **Unchanged:** a media player without the feature; the volume overlay of VOLUME_UP and
  VOLUME_DOWN; the buttons of the media player's own screen, which send one command per press;
  a touch on a page item of a media player, which sends its command once at the release.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `activities`: "Physical button mapping in an activity" gets the tap-and-hold rule of a
  press-and-hold media player.
- `platform-constraints`: "Input-to-command latency" counts from the release for the tap of a
  press-and-hold media player, as it already does for the remotes.

## Impact

- **Core-API:** the entity feature `press_and_hold` of a media player, the param `press` and the
  command `media_player.stop_send`. The core that provides them is remote-core with
  api-model-rs `MediaPlayerFeature::PressAndHold`; UI and core ship together in the firmware.
  - A core without the feature never announces it, so this UI behaves as before with it.
  - The core removes `press` and acknowledges `stop_send` for a driver without the feature, and
    sends the driver's own command identifier in `command`.
- **Code:**
  - `src/ui/entity/mediaPlayer.h` / `.cpp`: the feature `Press_and_hold`, `mappedButtonPressed`,
    `mappedButtonRepeated`, `mappedButtonReleased`.
  - `src/qml/components/entities/activity/deviceclass/Activity.qml`: forwards the press, the
    auto-repeats and the release of a media-player mapping to the entity.
  - `test/ui/test_media_player_entity.cpp` with the new target `testMediaPlayerEntity`.
- **Latency:** the tap of a press-and-hold media player is sent at the release, not at the press.
  This is the rule of `platform-constraints` for a release that resolves a tap.
