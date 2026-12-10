## MODIFIED Requirements

### Requirement: Custom UI pages
The remote's screen SHALL show the entity icon and name and render the pages of the `user_interface` option as horizontally swipeable pages with a page indicator when there is more than one. Each page SHALL be a grid of `grid.width` × `grid.height` cells (default 4 × 6); an item occupies `location` {x, y} with `size` {width, height} (default 1 × 1). Items of type `text` and `icon` SHALL be rendered as buttons showing the item's text and/or icon, and items of type `toggle` as a switch (see "Toggle item on remote pages"); other item types are ignored. An empty page SHALL read "Empty page" and "You can add UI elements via the Web Configurator". DPAD_LEFT and DPAD_RIGHT SHALL switch to the previous and next page unless mapped otherwise.

#### Scenario: Page with a 2×1 button
- **WHEN** a page item has `location` {x 1, y 2} and `size` {width 2, height 1} on a 4 × 6 grid
- **THEN** the button spans two cells starting in column 2, row 3

#### Scenario: Unsupported item type
- **WHEN** a page item has type `media_player`
- **THEN** nothing is rendered for it

## ADDED Requirements

### Requirement: Toggle item on remote pages
A `toggle` item on a page of a remote entity SHALL be the toggle widget of activity pages (see `entity-detail-controls`), bound to the `on_off` feature of the remote whose screen it is, whatever `entity_id` or feature the item names and also without a `toggle` object. A remote without the `on_off` feature SHALL show the item as unsupported. A tap SHALL send `remote.toggle` to a remote that also has `toggle`, otherwise `remote.off` when the switch is on and `remote.on` when it is off.

#### Scenario: Power switch
- **WHEN** the page of a remote in the state On has a toggle item
- **THEN** the switch is on

#### Scenario: Remote with toggle
- **WHEN** the user taps the toggle item on the page of a remote with the features `on_off` and `toggle`
- **THEN** `remote.toggle` is sent to that remote

#### Scenario: Remote with on and off only
- **WHEN** the user taps the toggle item on the page of a remote with `on_off` but without `toggle` that is Off
- **THEN** `remote.on` is sent

#### Scenario: Item without settings
- **WHEN** a toggle item on a remote page has no `toggle` object
- **THEN** it is rendered as a switch for the remote, with the item's text as label

#### Scenario: Remote with toggle only
- **WHEN** the remote has the feature `toggle` but not `on_off`
- **THEN** the toggle item shows the red mark at 0.4 opacity and a tap sends nothing
