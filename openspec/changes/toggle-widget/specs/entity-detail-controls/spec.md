## ADDED Requirements

### Requirement: Toggle widget on activity pages
A toggle item SHALL show a switch for its entity feature: `on_off` of a switch, light, media player, climate or remote, and `mute` or `shuffle` of a media player, with `on_off` when no feature is set. The switch SHALL be on for a switch, light or remote in the state On, a media player in On, Playing, Paused, Buffering or Standby, a climate device not Off, and a `muted` or `shuffle` that is true; otherwise it SHALL be off.

#### Scenario: Light
- **WHEN** a toggle item without a feature is bound to a light that is On
- **THEN** the switch is on

#### Scenario: Mute
- **WHEN** a toggle item with the feature `mute` is bound to a media player that reports `muted` true
- **THEN** the switch is on

#### Scenario: Unknown state
- **WHEN** the switch entity of a toggle item reports the state Unknown
- **THEN** the switch is off

#### Scenario: Media player in standby
- **WHEN** a toggle item is bound to the power of a media player in the state Standby
- **THEN** the switch is on, and a tap sends `media_player.off` to a player without `toggle`

### Requirement: Toggle widget command
A tap anywhere on a toggle item SHALL play the haptic click and send one command: `toggle`, or `mute_toggle` for mute, when the entity has the feature of that name; otherwise the off command (`off`, `unmute`) when the item shows on and the on command (`on`, `mute`) when it shows off. Shuffle SHALL send `shuffle` with `shuffle` false when it shows on and true when it shows off. A drag SHALL NOT change the switch; a horizontal drag from the item SHALL swipe the page.

#### Scenario: Entity with toggle
- **WHEN** the user taps a toggle item bound to a light with the feature `toggle`
- **THEN** `light.toggle` is sent, whatever the state of the light

#### Scenario: Entity without toggle
- **WHEN** the user taps a toggle item bound to a climate device that is heating
- **THEN** `climate.off` is sent

#### Scenario: Mute without mute toggle
- **WHEN** the user taps a toggle item for the mute of a media player with the features `mute` and `unmute` that is not muted
- **THEN** `media_player.mute` is sent

#### Scenario: Unknown state
- **WHEN** the user taps a toggle item bound to a switch without `toggle` in the state Unknown
- **THEN** `switch.on` is sent

#### Scenario: Shuffle
- **WHEN** the user taps a toggle item for the shuffle of a media player whose `shuffle` is false
- **THEN** `media_player.shuffle` is sent with `shuffle` true

### Requirement: Toggle widget feedback
A toggle item SHALL show the new state at once when it is tapped and then follow the entity. It SHALL show the entity state again at once when its command fails, and when the entity does not confirm within 3 s; a switch entity with `readable` false SHALL keep the state shown. A tap while a command to the entity is still unanswered SHALL be ignored.

#### Scenario: Confirmed
- **WHEN** the user taps a toggle item of a light that is Off and the light reports On one second later
- **THEN** the switch is on from the tap on and stays on

#### Scenario: Failed command
- **WHEN** the command of a tap on a toggle item fails
- **THEN** the switch returns to the state of the entity together with the error notification

#### Scenario: No confirmation
- **WHEN** the entity of a tapped toggle item reports no change for 3 s
- **THEN** the switch returns to the state of the entity

#### Scenario: Second tap
- **WHEN** the user taps a toggle item again before the core answered the first command
- **THEN** no second command is sent and the switch does not change

### Requirement: Toggle widget label and layout
The label of a toggle item SHALL follow the label rules of the select widget, on one line; without a label only the switch SHALL be shown. The item's `icon` SHALL be shown left of the label and SHALL NOT change with the state. With `label_position` `top`, and always on an item one cell wide, the label SHALL be centred above the centred switch; otherwise it SHALL be left aligned with the switch at the right edge. The switch SHALL keep the size of a settings switch unless the item is smaller.

#### Scenario: Switch only
- **WHEN** a toggle item has no `text` and `show_name` off
- **THEN** only the switch is shown, centred in the item

#### Scenario: Row
- **WHEN** a toggle item of 4 × 1 cells has the text "Mute" and no `label_position`
- **THEN** "Mute" is at the left edge and the switch at the right edge

#### Scenario: Narrow item
- **WHEN** a toggle item of 1 × 1 cells has a text and `label_position` `left`
- **THEN** the text is shown above the switch

#### Scenario: Unknown position
- **WHEN** a toggle item has the `label_position` `bottom`
- **THEN** the label is left of the switch

### Requirement: Toggle widget states
A toggle item SHALL be drawn off at 0.4 opacity with the red mark top right and send nothing when its entity type or feature is not toggle-capable or the entity's `features` lack what the feature needs: `on_off` for a media player, climate or remote, `mute_toggle` or `mute` with `unmute` for mute, `shuffle` for shuffle. Features not loaded yet SHALL be loaded once first. An unavailable entity SHALL show the red mark, its switch off and not dimmed, and refuse the tap.

#### Scenario: Cover
- **WHEN** a toggle item is bound to a cover
- **THEN** it is drawn at 0.4 opacity with the red mark, not dimmed, in the top right corner, and a tap sends nothing

#### Scenario: Media player without mute
- **WHEN** a toggle item with the feature `mute` is bound to a media player with `mute` but without `unmute` and `mute_toggle`
- **THEN** it is shown as unsupported

#### Scenario: Remote with toggle only
- **WHEN** a toggle item is bound to a remote with the feature `toggle` but without `on_off`
- **THEN** it is shown as unsupported

#### Scenario: Unavailable entity
- **WHEN** the user taps a toggle item whose entity is unavailable
- **THEN** no command is sent, the switch does not change and a notification says the entity is unavailable
- **AND** the icon and label stay dimmed as on other page widgets, the switch at full opacity so it stays recognizable

#### Scenario: Missing entity
- **WHEN** the entity of a toggle item is not configured
- **THEN** the switch is off, the label is the item's text and a tap sends nothing
