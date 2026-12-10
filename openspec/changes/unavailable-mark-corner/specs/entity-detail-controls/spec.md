## MODIFIED Requirements

### Requirement: Slider widget states
A slider item whose feature is not supported SHALL be drawn at 0.4 opacity with the red mark, which is not dimmed, and the value "—". For an unavailable entity the track, the value, the icons and the buttons SHALL be drawn at 15 % opacity and the label at 50 %, the value SHALL read "—" and the red mark SHALL be drawn in the top right corner of the item, 10 px from the edges and not dimmed. Without an entity the value SHALL read "—".

#### Scenario: Unavailable entity
- **WHEN** the entity of a slider item becomes unavailable
- **THEN** the value reads "—", the track fades to 15 % opacity and the red mark appears in the top right corner

### Requirement: Unavailable look of page widgets
Every page widget of an unavailable entity SHALL have the same look: a red link-slash mark of the same size, not dimmed, the label at 50 % opacity, and the value "—" and the other content at 15 % opacity. This SHALL apply to the sensor and select items as it does to the slider and number items. The sensor and slider items SHALL draw the mark in their top right corner, 10 px from the edges, as the web configurator's page preview does; the select and number items SHALL draw it before the label.

#### Scenario: Sensor and slider on one page
- **WHEN** a sensor item and a slider item on the same page show unavailable entities
- **THEN** both show the red mark in their top right corner, a label at 50 % opacity and "—" at 15 % opacity

#### Scenario: Unavailable select
- **WHEN** the entity of a select item becomes unavailable
- **THEN** the item reads "—" instead of its option, with the option and the chevron at 15 % opacity
