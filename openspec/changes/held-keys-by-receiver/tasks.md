## 1. The rule in the entities (C++)

- [x] 1.1 `src/ui/repeatingButtons.h`: the eight repeating buttons; `InputController::isRepeatingButton`
      for QML.
- [x] 1.2 `src/ui/entity/holdableEntity.h` / `.cpp`: the state of held buttons and touches, power
      commands, `heldCommand` (design.md D1-D3); `Remote` and `MediaPlayer` derive from it.
- [x] 1.3 `Remote`: `remote.send` or `remote.send_cmd` by feature, `pageButtonTapped`.
- [x] 1.4 `MediaPlayer`: MUTE, PLAY and POWER in `screenButtonCommand`; `activityBarCommand`.
- [x] 1.5 `EntityController`: `onHeldCommand`, `loadFeatures`, `endHeldButtons` (D3, D4, D6);
      `commandRetryPolicy` without the check for `repeat`.

  Verify: `cd test/build && ctest -R "testRemoteEntity|testMediaPlayerEntity|testEntityController|testCommandRetryPolicy"`.

## 2. Screens (QML), docs and changelog

- [x] 2.1 `ButtonNavigation.qml`: `repeatByButton` (D5), set by `BaseDetail.qml` and the activity bar.
- [x] 2.2 `Page.qml`: the activity bar forwards the press, the auto-repeats and the release.
- [x] 2.3 `media_player/ScreenButtons.qml` replaces `PressAndHoldButtons.qml` and the button setup of the
      five media-player screens; `MediaBrowser.qml` for PLAY and volume.
- [x] 2.4 `Activity.qml`, `Remote.qml`: the new signatures, features of the receivers.
- [x] 2.5 `docs/key-navigation.md`, `CHANGELOG.md`.

  Verify: `cd test/build && ctest -R testScreenStack`.

## 3. Verification

- [x] 3.1 `make test`.
- [x] 3.2 Format the changed lines, `./cpplint.sh`.
- [x] 3.3 Desktop build of the app.
- [ ] 3.4 `make ucr2`; `git checkout resources/translations/`.
- [ ] 3.5 Device: hold and tap on an IR remote, a Bluetooth remote, and an integration's remote and media
      player with and without `press_and_hold`, on their screens, in an activity and on the activity bar.

## 4. Repeats by the command (after the merge of #136)

- [x] 4.1 `HoldableEntity`: `repeatingCommand` for buttons and touches, taps at the release (D1a);
      `Remote::pressForm` keeps the entity commands of an IR remote on the press.
- [x] 4.2 `EntityController::onHeldCommand`: a media player's repeats wait for the answer (D1b).
- [x] 4.3 Tests, `CHANGELOG.md`, `docs/key-navigation.md`.
- [x] 4.4 The tables and the single-press commands in the entity documentation of core-api.
- [x] 4.5 `platform-constraints`: "Input-to-command latency" by the repeat mode.
- [x] 4.6 `Remote::isSinglePressCommand`: the keys of a Bluetooth remote that repeat (D1a).

## 5. Follow-up

- [ ] 5.1 Archive after `ir-button-tap-and-hold`, `touch-button-hold`, `remote-button-press-and-hold`
      and `media-player-press-and-hold`.
