Stacked on `touch-button-hold` and `remote-button-press-and-hold`: both modify "Holding a page
button of a remote", and the latter also "Physical button mapping in an activity"
and "Input-to-command latency".

## 1. The rule in the media-player entity (C++)

- [x] 1.1 `src/ui/entity/mediaPlayer.h`: add `Press_and_hold` to `MediaPlayerFeatures`.
- [x] 1.2 `src/ui/entity/mediaPlayer.h` / `.cpp`: `mappedButtonPressed`, `mappedButtonRepeated`,
      `mappedButtonReleased` and `isHoldCommand` (design.md D2, D3).
- [x] 1.3 `test/ui/test_media_player_entity.cpp` and the target `testMediaPlayerEntity` in
      `test/ui/CMakeLists.txt`: without the feature; tap; hold; a command with params and the
      power commands; a long-press mapping; a lost release; two buttons.

- [x] 1.4 `screenButtonCommand(button)` (D5) and the touch hold (D6), with their tests;
      `EntityController::cancelTouchHolds` also covers media players.

  Verify: `cd test/build && ctest -R testMediaPlayerEntity` passes.

## 2. Screen (QML) and changelog

- [x] 2.1 `Activity.qml`: a media-player mapping calls the entity's `mappedButton*` methods in
      `pressed`, `pressed_repeat` and `released`; the volume overlay stays.
- [x] 2.2 `Activity.qml`: a text or icon item of a media player gets the entity as `holdEntity`.
- [x] 2.3 `media_player/PressAndHoldButtons.qml`, registered in `resources/qrc/main.qrc`: the
      buttons of a press-and-hold media player call the `mappedButton*` methods (D5). The five
      detail screens in `media_player/deviceclass/` call it after their own button setup.
- [x] 2.4 `CHANGELOG.md`, "Unreleased", "Changed".

## 3. Verification

- [x] 3.1 `make test`.
- [ ] 3.2 Format the changed lines, `./cpplint.sh`.
- [ ] 3.3 `make linux`, then `make ucr2`; `git checkout resources/translations/`.
- [ ] 3.4 `DEV` simulator: an activity with a media player and its detail screen, with and
      without the feature; a page item held by touch.
- [ ] 3.5 Device: a driver with a `press_and_hold` media player, tap and hold of the D-pad and
      the volume buttons.

## 4. Follow-up

- [ ] 4.1 Archive after `ir-button-tap-and-hold`, `touch-button-hold` and
      `remote-button-press-and-hold`.
