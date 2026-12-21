## Why

A physical button mapped to a command of an integration's remote entity sends the plain command at
key-down, and the `press: true` repeats only from the first auto-repeat on, about 600 ms later. A
driver gets a tap first, then the hold. On an Android TV or Apple TV a long press of OK then
launches the focused app before the context menu
([#127](https://github.com/unfoldedcircle/remote-ui/issues/127)).

`ir-button-tap-and-hold` (#93) fixed this for IR remotes only, because no driver had a held state
then. The Integration API draft now has it: an entity with the feature `press_and_hold` gets
`send_cmd` with `press: true` while a button is held and `stop_send` at the release, and the Rust
integration SDK maps that onto `Hold` and `Release`
([integration-rust-sdk#177](https://github.com/unfoldedcircle/integration-rust-sdk/pull/177),
blocked by #127).

Two more gaps keep a driver from seeing a hold:

- the activity screen sends its repeats without `press: true`
  ([#69](https://github.com/unfoldedcircle/remote-ui/issues/69), item 2), so the core uses the old
  repeat mode there, with up to 4 sends per repeat;
- `remote.stop_send` doesn't name the command it ends.

This is an intermediate step to native key repeat (#69): IR remotes and press-and-hold drivers
get the held state and its end.

## What Changes

- **Tap and hold for press-and-hold remotes.** For a remote entity with the feature `press_and_hold`,
  a physical button without a long-press mapping whose short press is a single command:
  - the press sends nothing;
  - released before the first auto-repeat (a tap), the command is sent once, as configured, at the
    release;
  - held, every auto-repeat sends `remote.send {command, repeat: 4, press: true}` and the release
    sends `remote.stop_send {command}`. The plain command is not sent.
- **A single command** is a simple command (a `cmd_id` without `remote.`), or, for these remotes,
  a `remote.send` or `remote.send_cmd` whose only param is `command`. Page buttons already hold
  that form.
- **`press: true` on every screen.** The repeats of a held physical button and of a held page
  button carry `press: true` in an activity too, as on the remote's screen. The core keeps it only
  for a driver's remote with `press_and_hold`, drops it for other driver remotes (the old repeat mode)
  and ignores it for IR and Bluetooth remotes.
- **`remote.stop_send` names its command:** `{command}` of the held simple command.
- **Unchanged:**
  - IR remotes: the same tap and hold, the same IR output. On the wire, their repeats from an
    activity gain `press` and their stop gains `command`, and the core ignores both.
  - Bluetooth remotes and driver remotes without `press_and_hold`: the command at the press, the
    repeats, the stop. What reaches the device or the driver is the same as today.
  - Buttons with a long-press mapping, sequences and commands with their own params.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `remote-entity`:
  - new requirements "Tap and hold of a press-and-hold remote's command" and "Single command of
    a press-and-hold remote";
  - "Physical button mapping on the remote's screen": refers to it, and `remote.stop_send` carries
    `command`;
  - "Tap and hold of an IR remote's simple command": its other-remote scenario is limited to
    remotes without `press_and_hold`.
- `activities`:
  - "Physical button mapping in an activity": `press` on the repeats, `command` on the stop, and
    the reference to the new rule;
  - "Holding a page button of a remote": its repeats carry `press`.
- `platform-constraints`: "Input-to-command latency" measures the tap of a press-and-hold remote
  from the release, as for an IR remote.

## Impact

- **Hardware models:** Remote Two and Remote 3 alike; no hardware backend involved.
- **Core-API:** `execute_entity_command` with `remote.send {command, repeat, press}` and
  `remote.stop_send`, all sent today, and the entity feature `press_and_hold`, which the core already
  delivers. New on the wire: `command` in the params of `remote.stop_send`.
- **Core (remote-core `beta`, `50b9194d`): no change needed.**
  - `ExecuteEntityCommandMsg::from` (`crates/core/src/intg/messages.rs:262-300`) keeps `press` for
    a driver's remote with `press_and_hold`, removes it otherwise, and forwards `remote.stop_send` only
    with the feature.
  - The params go to the driver unchanged (`into_intg_command`, `:438`), so `press` and the stop's
    `command` arrive.
  - The IR path reads only `command` and `repeat` (`intg/internal/ir_remote.rs`), and stops
    without reading params. The Bluetooth path reads only `command` and drops the stop
    (`intg/internal/bt_remote.rs:45`).
  - The driver feature filter keeps `press_and_hold` (`IntgRemoteFeature::PressAndHold`). The
    feature was called `stop_send` when this change was first implemented. The core stores that
    name of a driver as `press_and_hold`, so the UI only knows the new name.
  - A unit test that pins `press` and the stop's `command` on the way to the driver is added in
    remote-core with this change.
- **Integration API:** `stop_send {command}` is what the draft
  (core-api `feat/remote-press-and-hold`) describes; its "TODO with command parameter?" is
  answered with yes.
- **Code:**
  - `src/ui/entity/remote.h` / `.cpp`: the feature `Press_and_hold`, the rule, no `sendPress`
    parameter.
  - `Remote.qml`, `Activity.qml`, `ButtonIcon.qml`: the `sendPress` argument and `holdSendPress`
    go.
- **Tests:** `test/ui/test_remote_entity.cpp`.
- **Third-party code and assets:** none.
- **Docs:** `CHANGELOG.md`.
