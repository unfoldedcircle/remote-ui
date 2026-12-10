## Context

Current state at `67794d6`:

- **Item types.** `Activity.qml:128-261` creates one component per item type in a `switch`: text
  and icon (`:129`), media_player (`:156`), sensor (`:172`), select (`:185`), slider (`:197`),
  number (`:222`), webview (`:238`). Another type is logged and skipped (`:260`).
- **Page widgets.** Four widget components are registered in `main.qrc:19-22`. `SliderWidget.qml`
  (1012 lines) is the only one bound to an entity feature: it resolves the feature per entity type
  in QML (`:187-275`), fetches missing features once (`:172-185`), refuses a drag on an unavailable
  entity (`:149-161`), shows the dragged value at once and falls back after 3 s (`:455-458`).
- **Switch control.** `Components/Switch.qml` (101 lines, 90 × 60) is the switch of the setting
  screens. It flips `checked` itself when it is clicked (`:37-43`) and animates the knob only on a
  change (`:76-79`).
- **Toggle commands.** `Switch::toggle()` (`switch.cpp:67`), `Light::toggle()` (`light.cpp:87`)
  and `MediaPlayer::toggle()` (`mediaPlayer.cpp:242`) send `toggle` with the feature and `on` /
  `off` from the entity state without it; the media player counts every state but Off as on.
  `Remote::toggle()` (`remote.cpp:60`) sends `on` / `off` and never `toggle`, as the
  `remote-entity` spec says ("Power commands"). `MediaPlayer::shuffle()` (`mediaPlayer.cpp:332`)
  sends `shuffle` with the inverted attribute. `MediaPlayer::muteToggle()`
  (`mediaPlayer.cpp:298`) has no
  fallback. `Climate` has
  `turnOn()` / `turnOff()` only (`climate.cpp:199-205`).
- **Command result.** The controller reports the end of a command to the entity through the
  virtual `Base::commandFinished()` (`entity.h:144`); only `Number` overrides it. QML cannot
  observe it. `Base::commandInProgress` notifies QML while a command of the entity is unanswered
  (`entity.h:190`).
- **Remote pages.** `Remote.qml:29-72` renders text and icon items; another type is logged and
  skipped (`:68`). The `remote-entity` spec says so ("Custom UI pages").
- **Keys.** The items of an activity page and of a remote page take no focus; the keys belong to
  the button mapping (ADR 0007).

## Goals / Non-Goals

**Goals:** the toggle item of proposal.md, with the feature table and the command choice unit
tested.

**Non-Goals:**

- No other widget on a remote page: sliders, sensors and selects stay activity only.
- No key handling in the widget, no focus on page items.
- `Remote::toggle()` is not changed. The widget does not call it (D2).
- No styles, colours, state text or confirmation (docs/tasks/toggle-widget/README.md, section 8).
- Repeat, covers and select entities are not toggle features.

## Decisions

### D1: The feature table is C++, not QML

`entity::ToggleFeature`, a QML singleton like `SliderStyle`, answers four questions for an
entity and a feature name: is it supported (`Supported`, `Unsupported`, `FeaturesUnknown`), is
it on, which command with which parameters changes it given the state shown (shuffle is
`shuffle` with `shuffle` true or false), and does the entity report its state (not a switch
with `readable` false). It takes the entity object and holds no state. Alternative: a
table in the widget as in `SliderWidget.qml`; rejected, the rules are logic without a test
(ADR 0009, ADR 0012).

### D2: The command follows the state shown, not the entity state

Without the toggle feature the command is chosen from what the widget shows. The entity's own
`toggle()` reads the entity state, which is the old one between the command result and the
`entity_change` event: a second tap would send the same command again. The widget sends the
command through `EntityController.onEntityCommand`, the path of an icon item, as
`<type>.<command>`.

### D3: Optimistic state with the slider's fallback

The widget keeps `shownOn`. A tap flips it and starts a single-shot 3 s timer. A change of the
attribute of its feature, the timer or a failed command set it back to the entity state. For a
switch with `readable` false the timer only ends the pending tap (D5) and keeps the state shown. The 3 s are the slider's (`SliderWidget.qml:458`).

### D4: A signal for the command result

`Base` gets the signal `commandResult(command, success)`, emitted where the controller calls
`commandFinished()`. The widget ends its optimistic state on a failure of its own command.
Alternative: wait for the 3 s timer as the slider does for a light; rejected, a switch that
stays on next to the error message reads as a success.

### D5: One command at a time

A tap is ignored, without a haptic click, while the command of the widget's previous tap is
unanswered or `commandInProgress` of the entity is set. The widget tracks its own command because
`commandInProgress` is only set 200 ms after a command is sent; the 3 s timer also ends it, so a
command the controller never reports cannot block the widget. The controller's deduplication only
drops identical commands, and `on` after `off` is not identical.

### D6: The switch is drawn by `Components.Switch`, the item takes the tap

The widget binds `checked` to `shownOn` and covers the whole item with one `MouseArea`, so
the switch never flips itself and the label is part of the target. It plays the haptic click on
an accepted tap only, not on every press as `HapticMouseArea` does. The switch keeps its fixed
size and is scaled down only when the item is smaller than the switch with its padding. A page
swipe that starts on the item stays a swipe: the mouse area acts on a click.

### D7: Unknown values fall back

`label_position` other than `top` is `left`; a missing or `default` feature is `on_off`; a
`show_name` that is not `true` is off (ADR 0018). An item without `toggle.entity_id` is skipped
with a log line, as a web view item without its id.

### D8: A remote page binds the toggle to its remote

`Remote.qml` creates the same `ToggleWidget` with the id of the remote entity whose screen it
is, and the feature `on_off`. It ignores `toggle.entity_id` and `toggle.feature`, which the core
removes or refuses there, and accepts an item without a `toggle` object. The widget itself does
not know on which page it is. A remote needs the `on_off` feature, here and on an activity
page: with `toggle` alone its state is unknown, and the item is shown as unsupported. A remote
with `on_off` and `toggle` gets `remote.toggle`.

### D9: Standby is on

A media player is on in the states On, Playing, Paused, Buffering and Standby (product
decision); Off, Unknown and Unavailable are off. A tap on a player in Standby without the
`toggle` feature therefore sends `off`. The power toggle of a media player needs its `on_off`
feature: with `toggle` alone its power state may not be reported.

### D10: Features are checked like the slider's

Entities are bulk loaded without features. `FeaturesUnknown` makes the widget fetch the entity
once and judge it after `featuresChanged`; until then it is shown as supported
(`SliderWidget.qml:172-185`).

## Risks / Trade-offs

Failure modes of the touched Core-API command and event handling:

- [The entity is deleted while a command is pending] → the widget drops its entity object and
  stops the timer, as the slider does on `entityLoaded`.
- [`commandResult` of another command of the entity ends the optimistic state] → the widget
  compares the command name with the one it sent.
- [The `entity_change` event arrives before the command result] → the attribute change already
  ended the optimistic state; the later result changes nothing.
- [A driver that confirms after more than 3 s] → the switch returns and then changes with the
  event, as a slider does.
- [The feature fetch never answers] → the widget stays shown as supported, as the slider.
- [An older core without the item type] → not possible, UI and core ship together (ADR 0005).
- [A remote with `toggle` but without `on_off`] → unsupported look, nothing sent; the core
  refuses to store such an item.
- [A remote page is open while its remote becomes unavailable] → the screen's own "Unavailable
  remote" handling applies; the widget additionally shows the unavailable look.

Resource impact: one single-shot timer per widget, running for at most 3 s after a tap; the knob
animation of `Switch.qml` runs only on a state change, so nothing runs on an idle page (no-idle
animation rule). One `get_entity` per widget whose entity has no features loaded, once. The tap
sends in the click handler, within the 20 ms budget. Binary size: one QML file and one small
class. Negligible.

## Migration Plan

None; the UI keeps no state. Verification target: the unit tests for `ToggleFeature`, and the
desktop simulator (`UC_MODEL=DEV`) against the core-simulator for the widget, on an activity
page and on a remote page. The widget has no
key handling, so a touch check is sufficient. The haptic click needs a device.

## Open Questions

None.
