## Context

Current State Analysis against commit `e833136` (`main`, 2026-12-15).

- **The timestamp is dropped.** `MediaPlayerAttributes` (`src/ui/entity/mediaPlayer.h:87-107`,
  19 values) has no `Media_position_updated_at`. `MediaPlayer::updateAttribute`
  (`src/ui/entity/mediaPlayer.cpp:792`) converts the attribute name to that enum, the conversion
  fails, no `case` matches and the value is discarded without a log line.
- **The position counts ticks.** One `QTimer` per player, 1000 ms, `Qt::VeryCoarseTimer`
  (`mediaPlayer.cpp:191-194`), runs while the state is Playing (`mediaPlayer.cpp:816-821`).
  `onPositionTimerTimeout` (`mediaPlayer.cpp:1062-1071`) sets `m_mediaPosition` to
  `min(m_mediaPosition + 1, m_mediaDuration)`. A tick that is late or does not fire (busy event
  loop, standby) is never made up.
- **A report is valid "now".** `Media_position` (`mediaPlayer.cpp:896-904`) stores `data.toInt()`
  when it differs from the counted value. The age of the report is unknown to the UI.
- **One variable, two meanings.** `m_mediaPosition` (`mediaPlayer.h:455`) is both the position the
  core reported and the position the UI counted.
- **Attributes arrive one by one.** `EntityController::onEntityChanged`
  (`src/ui/entity/entityController.cpp:740-773`) calls `updateAttribute` per attribute in the sorted
  order of the `QVariantMap` and `State` last. It is called for the live `entity_change` event
  (`entityController.cpp:213`) and for five answers that load entities (`:356`, `:515`, `:733`,
  `:853`, `:907`), without telling the entity which. The constructor applies the attributes in map
  order, state not last (`mediaPlayer.cpp:168-172`).
- **Tests.** `testEntityController::mediaPlayer_positionTimer_onlyAnnouncesAChange`
  (`test/ui/test_entity_controller.cpp:424-456`) sets the position with `updateAttribute` alone and
  fires the timer for a player that is not Playing. Both stop meaning anything once the position
  is committed per message and follows the time; the test is rewritten to send its changes through
  `onEntityChanged` with the state Playing and test clocks.
- **Readers.** `mediaPosition` is an `int` property (`mediaPlayer.h:270`) read by 7 QML files (39
  uses): the five device class screens, `activity/MediaComponent.qml` and `TouchSliderSeek.qml`.
  They need no change.
- **The Core-API carries the field.** core-api documents `media_position_updated_at` as an
  optional ISO 8601 string. Home Assistant, the source of most values today, sends it with
  microseconds and a `+00:00` offset, and positions with fractions (`0.962`).
- **Where the parts run.** The UI and the core run on the remote and share its clock. Most
  integration drivers run on the remote too; a driver can also run on another host of the user's
  network, and a driver can relay the clock of a third system (the Home Assistant server). The
  remote sleeps 30 s to 2 minutes after the last use (user setting).

How others solve it (researched 2026-12-15):

| System | Position at | Different clocks |
|---|---|---|
| Home Assistant frontend (`getCurrentProgress`) | browser `Date.now()` minus server timestamp, refreshed every second while playing | not corrected; only clamped to ≥ 0 after a "59:59" flash from small differences |
| Android `PlaybackState` | `position + speed × (elapsedRealtime − updateTime)` | avoided: a since-boot clock of one device |
| Google Cast (pychromecast) | local arrival time of the status message | immune; the error is the network latency |
| MPRIS2 | no timestamp; the client counts from arrival and from `Seeked` | not applicable |
| Spotify Web API | `progress_ms` with a `timestamp` that is not the sample time | clients count from arrival |

Nobody who compares wall clocks of two hosts corrects the difference. The robust designs count on
the receiver's own monotonic clock, and a foreign timestamp is needed only for a report that was
already old when it arrived. Home Assistant integrations also set the pair wrongly in practice
(core issues 86931, 128142, 33267, 169896), so the value needs plausibility rules.

A first version of this design let the UI learn the clock difference per integration from live
events within a 10 minute window. It was dropped: with sleep cycles of 30 s to 2 minutes and
about one fresh position report per track, the UI almost never sees a fresh report while awake;
the first changes after a wakeup are positions from before the sleep, which the UI cannot tell
from fresh ones; and what it learned expires while it sleeps. The estimate would have failed in
the wakeup case the change is for. The core sees which change is a driver's event and which the
answer to a states request, knows whether a driver runs on the remote, and lives across the
sleeps. The maintainer decided on 2026-12-15 that the core reports the timestamp on the remote's
clock, and the UI applies one rule.

## Goals / Non-Goals

**Goals:**

- A position that is right after a start of the UI, a reconnect, a wakeup and a late entity load.
- Never worse than today: without a usable timestamp the position counts from its arrival.
- No drift: the shown position is a function of time, not of ticks.
- No clock other than the remote's in the UI.

**Non-Goals:**

- Differences between the remote's clock and the clocks of drivers or other hosts, and a
  timestamp for drivers that send none: the core's part (remote-core change
  `media-position-timestamp`).
- A playback rate. The Core-API has none; the position advances at 1×, as in Home Assistant.
- Holding the target of a seek until the player confirms it, and the touch slider's repeated seek
  commands. Separate change.
- Stopping the 1 s refresh of a playing player that no screen shows. It exists today and is not
  made worse; separate change.
- Any change to QML.

## Decisions

### D1: The shown position is computed from an anchor

A new unit `MediaPosition` (`src/ui/entity/mediaPosition.{h,cpp}`, no `QObject`, the clocks passed
in) holds per player: the reported position in milliseconds, its age on arrival, the arrival time
on the boot clock and whether it advances. `shownSeconds(now, duration)` is
`floor((reported + age + (now − arrival)) / 1000)` clamped to `0..duration` while advancing, the
frozen value otherwise. A player advances only while it is Playing and has a duration: with a
duration of 0 (live content) it shows the reported position, without its age, as the spec's "No
duration" scenario says; a plain clamp to `0..0` would show 0. `MediaPlayer` keeps its timer, and the timeout sets `m_mediaPosition` to
that value instead of adding 1. A change of the state to or from Playing freezes or re-anchors at
the shown value.

The boot clock is `clock_gettime(CLOCK_BOOTTIME)` on Linux and a `QElapsedTimer` elsewhere
(desktop simulator on macOS). `QElapsedTimer` alone is `CLOCK_MONOTONIC` on Linux, which stands
still during suspend, while the media plays on.

`MediaPlayer` reads both clocks through two static functions that a unit test replaces with
`MediaPlayer::setClocksForTest(boot, wall)`, the pattern of `WebViewItem::set...ForTest`. A
constructor parameter would not do: the constructor commits the first position and is called by
`EntityController` with the core's data.

Alternative: keep counting ticks and correct only at a report. Rejected: it keeps the drift and
the standby gap, the two defects that need no timestamp to fix.

### D2: Position and timestamp are applied once per message

`Media_position` and `Media_position_updated_at` are stored as pending values in
`updateAttribute`. `entity::Base` gets a virtual `attributesApplied()` with an empty default;
`EntityController::onEntityChanged` calls it after the state; the `MediaPlayer` constructor calls
its own. There the anchor is set by this table:

| Message | Anchor |
|---|---|
| position or timestamp differs from the pair reported last, timestamp valid | position, age from the timestamp (D3) |
| new position without a valid timestamp | position, age 0 |
| only a new valid timestamp | last *reported* position, age from the timestamp |
| position and timestamp both as reported last | unchanged |
| only the timestamp reported last | unchanged |
| only a valid timestamp, no position reported yet | unchanged; the timestamp is remembered |
| position without any timestamp, equal to the shown one | unchanged (as today) |

"New" is judged against the values reported last, which are kept beside the shown position. The
age is applied only when the player is Playing after the message. The fourth row is what makes a
wakeup right: the core answers with the pair it holds, and the anchor's boot clock has counted
the sleep.

The state Off clears the anchor, the values reported last and the pending values of its own
message. Today a position in the same message as `off` is cleared, because the state is applied
last; committing the position after the state must not bring it back.

Alternative: commit with a queued call from `updateAttribute`. Rejected: a synchronous commit
keeps the unit tests free of an event loop.

### D3: The age is the remote's wall clock minus the timestamp

`age = max(0, QDateTime::currentMSecsSinceEpoch() at arrival − timestamp)`. The wall clock is
read once, at arrival; from then on only the boot clock counts, so a clock that is set later does
not move a shown position. No estimate, no state per integration, no difference between a live
event and a loaded entity.

Alternative: learn the clock difference in the UI. Rejected, see Context.

### D4: Parsing

`QDateTime::fromString(value, Qt::ISODateWithMs)`; a result with `Qt::LocalTime` (no zone in the
text) is reinterpreted as UTC. Verified with Qt 5.15.19 by `testMediaPosition`: Home Assistant's
`2026-12-15T07:30:00.123456+00:00` reads as 07:30:00.123 UTC (Qt takes the first fraction
digits), `Z`, other offsets and a value without a zone parse as intended. A JSON null (a null
`QVariant`, as the Core-API client converts it) counts as missing without a log line: the core
and Home Assistant send null for a player without a position. Any other invalid result is logged
in `lcMediaPlayer` when it arrives and treated as missing. A `media_position` of null reads as 0,
as `toInt()` did before. The position is read with `toDouble()` and kept in milliseconds; the property
stays an `int` of whole seconds.

## Risks / Trade-offs

Failure Mode Analysis (Core-API event handling, standby / resume):

- [A core without the remote-core change, or a timestamp the core could not convert] → the
  timestamp is on another clock and the position is off by the difference, as in Home Assistant's
  frontend; a timestamp in the future gives age 0 and the duration bounds what is shown. UI and
  core ship in one firmware release (ADR 0005).
- [The remote's clock is set between the core's timestamp and the arrival in the UI] → that one
  age is off by the step, until the next report. Rare (first time synchronisation after a start).
- [Wakeup: the UI reloads entities while the core still holds the pair from before standby] → the
  identical pair leaves the anchor alone, and the boot clock has counted the standby.
- [`CLOCK_BOOTTIME` does not advance over a suspend on one of the models] → the standby scenario
  fails; device check on a Remote Two and a Remote 3 before the implementation is merged.
- [`Qt::ISODateWithMs` and six fraction digits on Qt 5.15] → covered by a unit test with Home
  Assistant's format before anything else is built on it.
- [`CLOCK_BOOTTIME` in the static aarch64 build] → Linux ≥ 2.6.39 and glibc of the toolchain have
  it; the cross-build is part of the gates.

Resource impact: no new timer, no polling, no animation. The refresh stays one coarse 1 s timer
per playing player; its handler does a few integer operations more. Memory: one anchor (about 40
bytes) per media player. Binary size: one small class. No effect on frame rate or on the
input-to-command latency. Negligible against the budgets; not measured.

## Migration Plan

No stored data, no setting, no Core-API change; rollback is a revert.

Verification target:

- Unit tests (desktop) for `MediaPosition` with injected clocks: every row of D2, a timestamp in
  the future, a set clock, standby, the clamp, the parser (`testMediaPosition`); `MediaPlayer` with
  test clocks (`testUiEntities`: created Playing with an old timestamp, null values, a malformed
  timestamp, Off in the same message; `testEntityController`: the commit after the state through
  `onEntityChanged`, the same pair loaded again, the 1 s refresh).
- Simulator (`UC_MODEL=DEV` with the core-simulator and its Home Assistant media player template,
  which sets `media_position_updated_at`): start the UI in the middle of a track; reconnect.
- A real device for what the simulator cannot do: standby and wakeup during playback on both
  models, with a core that has the remote-core change.

## Open Questions

- None for the UI. The clock questions moved to the remote-core change.
