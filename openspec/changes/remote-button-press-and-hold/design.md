## Context

See proposal.md, "Why". This change is stacked on `ir-button-tap-and-hold` (#93) and
`touch-button-hold`, which are implemented and not archived yet.

### Current State Analysis (commit `ba36089`, `main`, v0.89.0)

**Remote entity, `src/ui/entity/remote.cpp`.**

- `mappedButtonPressed` (`:68-78`) sends nothing only when `isIrTapOrHold` (`:254-256`):
  `isIrRemote() && isSimpleCommand(cmdId) && !hasLongPress`. Every other remote sends `cmdId` at
  the press.
- `mappedButtonRepeated` (`:80-97`): a simple command is sent as
  `remote.send {command, repeat: 4}`, plus `press: true` only when `sendPress`. Any other command
  is repeated verbatim.
- `mappedButtonReleased` (`:99-112`): the tap of an IR remote, otherwise `remote.stop_send` with
  empty params for a simple command.
- `touchHoldCommand` (`:162-185`) already takes a `remote.send` or `remote.send_cmd` whose only
  param is `command` as the simple command it holds, for every remote.
- `RemoteFeatures` (`remote.h:20`) is `Send, Send_cmd, On_off, Toggle`. A remote with `press_and_hold`
  logs "Ignoring unsupported feature" and can't be asked for it (`entity.h:106-125`).

**Callers of `sendPress`: 4.**

- `Remote.qml:104` passes `true`, `Activity.qml:368` passes `false` (physical buttons).
- `ButtonIcon.qml:47, 108` has `holdSendPress`, set to `true` in `Remote.qml:41` and `false` in
  `Activity.qml:142` (page buttons).

**Core (remote-core `beta`, `50b9194d`).** See proposal.md, "Impact": `press` and the params of
`remote.stop_send` reach a driver's remote with `press_and_hold` unchanged, and the IR and
Bluetooth paths ignore both. No remote of the core's own integrations has the feature
`press_and_hold`
(`features_from_commands`, `entity/model/remote.rs:473`; Bluetooth: `send_cmd`, `send_key`).

**Drivers.** The Rust integration SDK starts a `Hold` at the first `send_cmd` with `press: true`,
ends it at `stop_send`, or after 300 ms without a request. The UI's repeat period is 150 ms.

### Constraints

- ADR 0005: which remote gets a held state is the core's decision.
- ADR 0012: the rule stays in C++. ADR 0009: unit tests.
- IR remotes must behave as today, and Bluetooth remotes must not be affected.

## Goals / Non-Goals

**Goals:**

- A driver's remote with `press_and_hold` gets a tap or one held key from a physical button, never a
  tap followed by a hold, on the remote's screen and in an activity.
- A held key, physical or on a page, reaches such a driver as `press: true` requests and one
  `stop_send {command}`, on both screens.

**Non-Goals:**

- A hold from key-down and pacing the repeats to one in flight (#69, rule 2).
- `remote.stop_send` after a long press and lost releases (#69, items 5 and 6): unchanged.
- The feature `press_and_hold` for IR remotes in the core, which would make the rule feature-only: it
  needs a migration of stored entities and touches the IR behaviour.
- Any change for Bluetooth remotes.

## Decisions

### D1 — The gate is IR or the feature `press_and_hold`

`tapOrHold = (isIrRemote() || hasFeature(Press_and_hold)) && <single command> && !hasLongPress`.
`RemoteFeatures` gets `Press_and_hold`.

- *Alternative: every integration remote.* A driver without `press_and_hold` runs the old repeat mode,
  where the command at the press is the first step. Its taps would be delayed and its holds would
  start 600 ms late for nothing. Rejected.
- *Alternative: let the core decide.* The core can't: only the UI knows at the press that a hold
  may follow. It can only gate what is sent, which D3 uses.

### D2 — A single entity command counts for press-and-hold remotes only

`holdCommand(cmdId, params)` returns the command a mapped button holds:

- a simple command: `cmdId`;
- with the feature `press_and_hold`: the `command` of a `remote.send` or `remote.send_cmd` that has no
  other param, if it isn't empty;
- otherwise nothing.

The check of the single entity command is shared with `touchHoldCommand`, which keeps its own
power-command exclusion. An IR remote without the feature keeps today's rule (simple commands
only), so its `remote.send {command}` mappings don't change.

- *Alternative: use `touchHoldCommand` for mapped buttons.* It never holds a power command, and
  it would change IR remotes. Rejected.

### D3 — `press: true` always; the core gates it

`mappedButtonRepeated` and `touchPressed` lose `sendPress`; the repeat is always
`remote.send {command, repeat: 4, press: true}`. `ButtonIcon.holdSendPress` goes.

- *Alternative: `sendPress = hasFeature(Press_and_hold)`.* The same result with a rule the core
  already has (`messages.rs:285-297`). Rejected.

### D4 — `remote.stop_send` carries the command

The release of a held single command sends `remote.stop_send {command}`. A driver can then tell
which key ended; the SDK tests a stop of another command. IR stops the emitter and Bluetooth
drops the stop, both without reading params.

### D5 — The rule

`hold = holdCommand(cmdId, params)`:

| Entry point | `tapOrHold` | otherwise |
|---|---|---|
| pressed | forget that `button` is held; send nothing | send `cmdId` with `params` |
| repeated | — (see below) | — |
| released | held: `remote.stop_send {command: hold}`; not held: `cmdId` with `params` | `hold` not empty: `remote.stop_send {command: hold}` |

Repeated, for every remote: with `hold`, mark `button` as held and send
`remote.send {command: hold, repeat: 4, press: true}`; without, send `cmdId` with `params`.

## Risks / Trade-offs

Input handling is a risky surface:

- [A driver with `press_and_hold` expects the command at the press] → none is released: the SDK's
  press-and-hold is blocked by #127, and no released driver offers the feature.
- [An IR remote behaves differently] → its rule is untouched (D1, D2). Its wire messages gain
  `press` from an activity, which the remote's screen sends today, and `command` on the stop;
  the core's IR path reads neither. Pinned by the existing IR tests and a remote-core test.
- [A Bluetooth remote is affected] → it has no `press_and_hold`, so the gate is false; the core reads
  only `command` of a `send` and returns at `stop_send`.
- [A driver without `press_and_hold` gets `press` from an activity now] → the core removes it
  (`messages.rs:295-297`) and doesn't forward the stop: the driver gets what it gets today.
- [The entity gains or loses `press_and_hold` between the press and the release] → one press is sent
  twice or not at all. Features change only when the entity is reconfigured; accepted.
- [A repeat arrives more than 300 ms after the last] → the driver ends the hold and the next
  repeat starts a new one. The UI sends its repeats without waiting for answers, so this needs a
  stalled UI or connection; the driver's limit is the intended safety.
- [A held power button of a press-and-hold remote sends a hold] → as for an IR remote today. The
  driver decides what a held power key does.
- [Release lost, screen closed during a hold, input blocked] → as in `ir-button-tap-and-hold`:
  the next press is a tap or a hold again, and the driver's 300 ms limit ends a hold whose stop
  is lost.
- [A tap is sent at the release, later than today] → the intent, as for IR; the latency rule
  measures it from the release (`platform-constraints` delta).
- [A hold starts about 600 ms after key-down, without a first step] → the intent. Volume holds on
  a press-and-hold driver feel it; named in the CHANGELOG entry.

**Resource impact:** no timer and no new state; one feature lookup per key event. Negligible.

## Migration Plan

- No data migration. Rollback is reverting the commit.
- No release gate: the core needs no change, and a driver opts in with `press_and_hold`.
- **Verification:**
  - **Unit tests** (`testRemoteEntity`): the rule of D5 for IR, Bluetooth and integration remotes
    with and without `press_and_hold`.
  - **`DEV` simulator against the core-simulator**, keypad only, for the command sequence
    (`lcEntityController` debug log) on the remote's screen and in an activity.
  - **Device** (Remote Two and Remote 3) with the Rust SDK example `long_command`: tap and hold
    arrive as `Send`, and as `Hold` and `Release`. An IR remote with a dock and a Bluetooth
    remote, unchanged.

## Open Questions

- Does a configured entity get the feature `press_and_hold` when its driver adds it in an update,
  or only when it is configured again? Not checked in the core; the device verification answers it.
