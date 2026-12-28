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

### D1a - The command decides what repeats

The first version of this change decided by the button for a receiver without `press_and_hold`: eight
buttons repeated whatever they were mapped to, and a touch repeated every command but power. So
`fast_forward` on NEXT didn't repeat, a mute toggle on a held page button did, and a button and a touch
with the same command behaved differently.

Now `repeatingCommand` decides for both. The names of simple commands are free text, so the single-press
commands are a list of names and name patterns (`isSinglePressCommand`), the same for `media_player.home`
and a simple command `HOME`. An unknown name repeats: a missing repeat can't be worked around, an
unwanted one needs a held button. The list only applies without `press_and_hold`. There, a held HOME
is not a long press but several presses, which is another function on many devices, e.g. the app
switcher.

- *Alternative: a list of the commands that repeat.* No simple command of an integration would repeat.

The core's Bluetooth remotes are the exception. Their commands are Bluetooth key names such as `KEY_RETURN`,
a fixed set of over 300 of which few make sense to repeat, so here the list names the keys that do
(`Remote::isSinglePressCommand`). It is limited to `uc_bt.main`: integrations use names such as `KEY_VOLUP`.

The IR remote keeps its behaviour, also the entity commands on the press (`Remote::pressForm`).

### D1b - A media player's repeats wait for the answer

Without `press_and_hold` a driver handles every repeat as a press. One that needs longer than the 150 ms
between two repeats would run on after the release. `heldCommand` tells the controller to drop such a
repeat while the same command is pending, as the duplicate check did before for plain commands. A driver
with the feature must get every repeat: it ends a hold if none arrives within its timeout, 500 ms by
default. Remotes were never paced, and drivers expect their `repeat` count, so they are not paced either.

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
- [A tap acts at the release, held volume starts after 600 ms] → accepted: a button and a touch are the
  same, and no device gets a press in front of a hold.
- [A toggle with an unknown name, e.g. "NIGHT", repeats] → the driver can offer it as `..._TOGGLE`, or
  announce `press_and_hold`.
