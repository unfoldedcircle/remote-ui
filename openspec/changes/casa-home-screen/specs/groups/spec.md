## MODIFIED Requirements

### Requirement: Group tile on a page
A closed group tile SHALL be 130 px high and show a chevron, the group name (up to two lines) and "1 entity" / "<n> entities", plus an on/off switch at the right. The switch is checked when at least one entity of the group is on. A group SHALL have an open mode, `inline` or `page`, held by the UI on the remote and defaulting to `inline`. Tapping the tile opens it if it has entities: an `inline` group lists the entities under the tile as full entity rows (140 px each, 10 px apart) and closes on the next tap, and a `page` group opens its room page instead (see `casa-home`, "The room page"). Opening and closing an `inline` group animate over 300 ms.

#### Scenario: Group switch
- **WHEN** the switch is tapped
- **THEN** every entity of the group is turned on if the switch was off, otherwise every entity is turned off

#### Scenario: Empty group
- **WHEN** a group has no entities
- **THEN** the chevron is dimmed, the switch is hidden and tapping does not open the tile, in either open mode

#### Scenario: Reorder mode
- **WHEN** the page reorder mode is entered
- **THEN** an open group closes and the switch is hidden

#### Scenario: Group edit menu
- **WHEN** the tile is long-pressed (outside reorder mode) or "Edit <group name>" is chosen in the page menu
- **THEN** a menu titled with the group name offers "Rename", "Edit entities", "Open as a page" and "Delete"; for a restricted profile the long press shows the warning notification "Profile is restricted" instead

#### Scenario: Switching the open mode
- **WHEN** "Open as a page" is chosen in the group's edit menu
- **THEN** the group's open mode is `page` from the next tap on, the setting is kept on the remote across a restart, and the entry reads "Open in the list" while the mode is `page`

#### Scenario: Open mode of a group the remote has not seen
- **WHEN** a group arrives from the core that the remote holds no open mode for
- **THEN** its open mode is `inline`

#### Scenario: Open mode of a deleted group
- **WHEN** a group whose open mode is `page` is deleted
- **THEN** the kept open mode is discarded with it
