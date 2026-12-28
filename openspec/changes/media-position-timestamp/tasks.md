# Tasks

Phase 2 depends on phase 1; phase 3 on phase 2. Phase 1 touches only new files and the two file
lists.

## 1. Position and clock units

- [x] 1.1 `src/ui/entity/mediaPosition.{h,cpp}`: `MediaPosition` (anchor, `shownSeconds`, the
      table of design D2, the age of D3), the timestamp parser (D4), the boot clock helper (D1)
- [x] 1.2 Register both files in `remote-ui.pro` (`HEADERS` and `SOURCES`)
- [x] 1.3 `test/ui/test_media_position.cpp` and a `testMediaPosition` target in
      `test/ui/CMakeLists.txt`: every scenario of the spec delta, the parser with Home
      Assistant's format (`2026-12-15T07:30:00.123456+00:00`), `Z`, no zone and garbage

## 2. Media player

- [x] 2.1 `entity::Base`: virtual `attributesApplied()`, empty by default;
      `EntityController::onEntityChanged` calls it after the state
- [x] 2.2 `MediaPlayer`: `Media_position_updated_at` in `MediaPlayerAttributes`, pending position
      and timestamp, commit in `attributesApplied` and at the end of the constructor, the state
      change freezes or re-anchors, the timer timeout sets the computed position, Off clears the
      anchor
- [x] 2.3 Add `mediaPosition.cpp` to every test target that compiles `mediaPlayer.cpp`
      (`test/ui/CMakeLists.txt`, 4 targets) and to the other test areas that do
- [x] 2.4 Unit test in `test_entities.cpp`: a player created Playing with a timestamp of 2 minutes
      ago shows 120; a failing test first
- [x] 2.5 `CHANGELOG.md` entry under `## Unreleased` / `### Fixed`

## 3. Verification

- [x] 3.1 Desktop build, `./cpplint.sh`, `./design-check.sh`, `make test`, `make ucr2`
- [ ] 3.2 Simulator: UI started in the middle of a track of the Home Assistant template player;
      reconnect of the core
- [ ] 3.3 Device, both models, with a core that has the remote-core change
      `media-position-timestamp`: standby and wakeup while playing; a player of an integration on
      the remote, one of Home Assistant and one of a driver that sends no timestamp
- [ ] 3.4 Feed deviations back into the artifacts; `openspec validate media-position-timestamp
      --strict`; archive
