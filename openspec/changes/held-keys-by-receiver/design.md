## Context

- `Remote` and `MediaPlayer` each had their own copy of the tap-and-hold state machine
  (`remote-button-press-and-hold`, `media-player-press-and-hold`). The activity bar, the media
  browser and the media-player screens without `press_and_hold` bypassed both.
- `ButtonNavigation` runs `pressed` again for every auto-repeat unless a screen declares
  `pressed_repeat`, whatever the button.
- The entity list the UI loads in bulk has no features. They arrive with `get_entity`, which a screen
  requests for its own entity only.

## Goals / Non-Goals

**Goals:**

- One rule for a held button, in one place, for every screen.
- A configured command is never treated as a repeat.

**Non-Goals:**

- Key-down at the press and key-up at the release: native key repeat (#69).
- Where the volume overlay is shown.
- Holding HOME and BACK on a control screen: a long press of them closes the screen.

## Decisions

### D1 - A shared base class `HoldableEntity`

It holds the state of the pressed buttons and of the touch hold. `Remote` and `MediaPlayer` only say
what is held, whether they take a tap or a hold, and how a repeat and a stop look. This replaces
D1 of `media-player-press-and-hold`, which kept two copies: both now follow the same rule.

- *Alternative: a helper object per entity.* Needs the same callbacks plus an owner.

### D2 - The features at the press decide

The press stores what the button holds. Repeats and the release use the stored state, so a feature
update during a hold can't leave a hold without its stop.

### D3 - The UI's own held commands have their own signal

`HoldableEntity::heldCommand` carries repeats and stops, `Base::command` everything else. The entity
controller marks the former as a held press. It no longer guesses from `remote.send` and `repeat`.

### D4 - Features are fetched for the receivers

`EntityController::loadFeatures` requests an entity as long as its features are unknown.
An activity screen and the activity bar call it for the remotes and media players they send to.
Until the answer arrives an IR remote is recognised by its integration, and any other receiver is
treated as one without `press_and_hold`.

### D5 - `repeatByButton` in `ButtonNavigation`

Control screens and the activity bar opt in to the eight repeating buttons. Settings pages keep the
repeat of every button: a held key moves a selection there, it doesn't send a command.

### D6 - The end of a hold

`EntityController::endHeldButtons` ends every held button. A control screen calls it when it closes,
the media browser too, and the activity bar when it loses the buttons to another screen.

## Risks / Trade-offs

- [An older core passes `press` and `stop_send` of a media player on to its driver] → UI and core ship
  together in the firmware; noted in the changelog.
- [The first press right after a connect comes before the features] → the receiver is treated as one
  without hold support for this press, which every device accepts.
