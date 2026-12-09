## ADDED Requirements

### Requirement: Page header background dim
The background image of a page header SHALL be covered by a black scrim whose opacity is the page's `image_dim` percentage, clamped to 0–80 %. A missing, non-numeric or non-finite `image_dim` SHALL give 70 %. The dim SHALL follow every page the core delivers, in a page list or a page event. The fade to black at the bottom of the header SHALL be drawn at every dim.

#### Scenario: Page without a dim
- **WHEN** a page with a background image has no `image_dim`
- **THEN** the image is covered by a 70 % black scrim

#### Scenario: Dim set
- **WHEN** a page with a background image has `image_dim` 20
- **THEN** the image is covered by a 20 % black scrim and the bottom of the header still fades to black

#### Scenario: Dim out of range
- **WHEN** a page has `image_dim` 95, or -10
- **THEN** the scrim is 80 %, or 0 %

#### Scenario: Dim changed in the Web Configurator
- **WHEN** the core reports a page change event whose page has a different `image_dim`
- **THEN** the header of that page shows the new dim while the page stays on screen
