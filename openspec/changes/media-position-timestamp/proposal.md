## Why

A media player's position is wrong whenever the reported `media_position` is not fresh when it
reaches the UI. The UI treats every reported position as valid "now" and counts on from it: after a
start of the UI, a reconnect, a wakeup or a late load of the entity it shows the position the
driver sent last, which can be minutes old, and a player whose integration reports the position
only at play, pause, seek and track change (most Home Assistant players) is behind for the rest of
the track. The Core-API carries the answer, `media_position_updated_at`, the time the position was
valid, and the UI drops it. In addition, the position is counted in timer ticks, not in time, so it
falls behind with every late or missed tick and stands still during standby.

## What Changes

- The UI reads `media_position_updated_at` and shows a reported position advanced by its age.
- While a player plays, the shown position follows the time passed since the report, measured on
  the remote's own clock including standby, not a count of ticks.
- The UI compares the timestamp with the remote's clock only. The core reports it on that clock,
  for every position; differences to the clocks of drivers and other hosts are the core's part
  (maintainer decision, 2026-12-15).
- A timestamp that is missing, malformed or in the future is not used; the position then counts
  from its arrival, as today.
- No change of what the screens draw: the same elapsed time, remaining time and bar.

## Capabilities

### New Capabilities

<!-- None. -->

### Modified Capabilities

- `media-player`: how the shown media position is derived from the reported position, its
  timestamp and the playback state.

## Impact

- **Hardware models:** both, Remote Two and Remote 3; nothing is model specific.
- **remote-core dependency:** the remote-core change `media-position-timestamp`, shipped in the
  same firmware release (ADR 0005). With it the core reports `media_position_updated_at` on the
  remote's clock with every `media_position`, in `entity_change` events and in the `get_entities`
  / `get_entity` answers (core-api `doc/entities/entity_media_player.md`). No new message or
  field. Against a core without that change the UI still works: a timestamp is used as it comes,
  and without one the position counts from its arrival.
- **Third-party code:** none added.
- **Code:** `src/ui/entity/mediaPosition.{h,cpp}` (new), `src/ui/entity/mediaPlayer.{h,cpp}`,
  `src/ui/entity/entity.h`, `src/ui/entity/entityController.cpp`, `remote-ui.pro`,
  `test/ui/CMakeLists.txt`, `test/webview/CMakeLists.txt`, `test/ui/test_media_position.cpp`
  (new), `test/ui/test_entities.cpp`, `test/ui/test_entity_controller.cpp`, `CHANGELOG.md`.
