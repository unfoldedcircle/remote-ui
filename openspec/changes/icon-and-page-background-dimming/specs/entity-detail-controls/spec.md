## MODIFIED Requirements

### Requirement: Entity tile content
An entity tile SHALL be 130 px high and show the entity icon (100 px) at the left, the name (up to two lines, elided) and a one-line state line. The icon SHALL be at full opacity when the entity counts as active and at 40 % otherwise: Button when Available or On; Switch and Light when On; Climate when neither Off nor Unavailable; Cover when Open; Macro, Sensor and Select always. A tile of an entity that is not enabled SHALL be shown at 50 % opacity with a ban icon in place of the entity icon. A red link-slash icon SHALL precede the state line when the integration state is known and not `connected`. The state line SHALL be: the state text for Button and Switch; the state text followed by the brightness as a rounded percentage of 255 for a Light that is On (e.g. "On 50%"); the state text followed by the current temperature and unit label for Climate (e.g. "Heat 21.5°C"); the state text followed by the position for Cover (e.g. "Open 40%"), and the state text alone as long as the cover has not reported a position; value, a space and unit for Sensor (value only for binary sensors); the current option for a Select that is On, otherwise its state text; nothing for Macro. A cover's state line SHALL be refreshed whenever the core reports a new `position`, including a report that carries no state. A light that was Unavailable or Unknown SHALL keep its brightness, so that when it is On again — for example after its integration reconnected — the percentage is shown again without a new brightness report. A climate entity's temperature SHALL be shown whatever its value, 0 included, with the unit of the entity from the moment the tile is shown; a climate entity with feature `current_temperature` SHALL show "—" in place of the temperature as long as it has not reported a numeric current temperature, or when it reports none (null or a non-numeric value), and a climate entity without that feature and without a reported temperature SHALL show the state text alone.

#### Scenario: Dimmed light
- **WHEN** a light is On with brightness 128
- **THEN** its state line reads "On 50%"

#### Scenario: Light turned off
- **WHEN** the core reports state `off` for a light
- **THEN** the state line reads "Off" and the brightness is reset to 0

#### Scenario: Cover position text
- **WHEN** the core reports only a new `position` for a cover without a state change
- **THEN** the percentage in the tile's state line is updated right away

#### Scenario: Closed cover tile
- **WHEN** a cover reports state `closed`
- **THEN** its tile icon is dimmed to 40 % and the on/off control of the same tile is off; an open cover shows both lit

#### Scenario: Light back from unavailable
- **WHEN** a light that was On with brightness 128 becomes Unavailable and is then reported On again without a new brightness
- **THEN** its state line reads "On 50%" again

#### Scenario: Climate at zero degrees
- **WHEN** a climate entity in state Heat reports a current temperature of 0 as its first value
- **THEN** its state line reads "Heat 0°C"

#### Scenario: Climate without a current temperature
- **WHEN** a climate entity with feature `current_temperature` in state Heat has not reported a current temperature yet, or reports `current_temperature` as null
- **THEN** its state line reads "Heat --"

#### Scenario: Unavailable climate tile
- **WHEN** a climate entity reports state `unavailable`
- **THEN** its tile icon is dimmed to 40 %
