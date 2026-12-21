Stacked on `ir-button-tap-and-hold` and `touch-button-hold`. One PR: the C++ signature change and
its QML callers can't be split.

## 1. The rule in the remote entity (C++)

- [x] 1.1 `src/ui/entity/remote.h`: add `Press_and_hold` to `RemoteFeatures`.
- [x] 1.2 `src/ui/entity/remote.h` / `.cpp`: add `holdCommand(cmdId, params)` (design.md D2),
      sharing the single-entity-command check with `touchHoldCommand`; replace `isIrTapOrHold`
      with the gate of D1; implement the table of D5.
- [x] 1.3 Remove `sendPress` from `mappedButtonRepeated` and `touchPressed`, and
      `m_touchSendPress`: the repeat always has `press: true` (D3). The stop carries `command`
      (D4).
- [x] 1.4 `test/ui/test_remote_entity.cpp`:
  - a remote with `press_and_hold`: tap, hold, a single `remote.send_cmd {command}` as tap and as
    hold, a command with its own params, a long-press mapping, a lost release;
  - an integration remote without `press_and_hold` and a Bluetooth remote: the command at the press,
    also for `remote.send_cmd {command}`;
  - an IR remote: `remote.send {command}` is still sent as configured;
  - the existing cases without the `sendPress` column, with `press` on every repeat and `command`
    on every stop.

  Verify: `cd test/build && ctest -R testRemoteEntity` passes. No new files to register.
  `test/ui/test_entity_controller.cpp` calls `touchPressed` too and loses the argument.

## 2. Screens (QML) and changelog

- [x] 2.1 `Remote.qml` and `Activity.qml`: drop the `sendPress` argument of
      `mappedButtonRepeated` and the `holdSendPress` property.
- [x] 2.2 `ButtonIcon.qml`: remove `holdSendPress` and its argument to `touchPressed`.
- [x] 2.3 `CHANGELOG.md`, "Unreleased", "Changed": a button mapped to a command of an
      integration's remote with press-and-hold support sends a tap at the release and a held
      button only as a hold, on the remote's screen and in an activity; the hold starts after the
      key-repeat delay. Link #127.

## 3. Verification

- [x] 3.1 `make test`.
- [ ] 3.2 Format the changed lines, `./cpplint.sh`, `./design-check.sh`. Only `./design-check.sh`
      ran (clean): `git clang-format` and `cpplint` aren't installed on the machine used.
- [ ] 3.3 `make linux`, then `make ucr2`; `git checkout resources/translations/`. `make linux`
      done; `make ucr2` open.
- [ ] 3.4 `DEV` simulator against the core-simulator, keypad only: tap and hold on an IR remote
      and on an integration remote, on the remote's screen and in an activity.
- [ ] 3.5 Device, Remote Two and Remote 3: the Rust SDK example `long_command` (tap, hold,
      release); an IR remote with a dock and a Bluetooth remote, unchanged.
- [x] 3.6 `openspec validate remote-button-press-and-hold --strict`.

## 4. remote-core (separate repository, `beta`)

- [x] 4.1 `crates/core/src/intg/messages.rs`, tests: `remote.send {command, repeat, press: true}`
      of a remote with `press_and_hold` becomes `send_cmd` with `press` kept, and
      `remote.stop_send {command}` becomes `stop_send` with `command` kept, through
      `ExecuteEntityCommandMsg::from` and `into_intg_command`.

## Workflow follow-up

- Archive after `ir-button-tap-and-hold` and `touch-button-hold`: this change modifies their
  requirements.
