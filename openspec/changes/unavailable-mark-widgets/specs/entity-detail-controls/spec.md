## ADDED Requirements

### Requirement: Unavailable mark on button, media and web view items

The text and icon items, the media item and the web view item of an activity UI page SHALL show the red link-slash mark (`ui.unavailableMarkSize`) in their top right corner, 10 px from the edges and above their content, while their entity is loaded and unavailable; a text or icon item's entity is that of its `command`. Their content SHALL not be dimmed. The buttons of a remote entity's pages SHALL show no mark.

#### Scenario: Button of an unavailable entity

- **WHEN** the entity of a text or icon item's command becomes unavailable
- **THEN** the item shows the red link-slash in its top right corner

#### Scenario: Entity available again

- **WHEN** the entity of a marked media or web view item becomes available
- **THEN** the mark disappears
