## MODIFIED Requirements

### Requirement: Sensor device classes and units
A sensor SHALL use device class `custom` (also for an empty or unknown class), `battery`, `current`, `energy`, `humidity`, `power`, `temperature`, `voltage`, `date`, `duration`, `timestamp` or `binary`. The `value` SHALL be shown without unit conversion, formatted as the requirements "Sensor value format", "Sensor date format", "Sensor duration format" and "Sensor timestamp format" describe. The options `native_unit`, `min_value` and `max_value` SHALL NOT affect what is shown.

#### Scenario: Temperature in a US unit system
- **WHEN** a temperature sensor without `unit` attribute and without `decimals` option reports value 21.456 and the unit system is US
- **THEN** it is shown as "21.46 °C"

#### Scenario: Duration without a unit
- **WHEN** a duration sensor without `unit` attribute reports value 90
- **THEN** it is shown as "90 s"

### Requirement: Sensor widget on activity pages
A sensor item on an activity UI page SHALL show a one-line label, elided, and below it "<value> <unit>" on up to two lines. The label SHALL be the entity's `custom_label` when the item's `show_label` is on and the label is set, otherwise the item's text. The unit SHALL be left out when `show_unit` is off. A missing or unavailable entity and an empty value SHALL show "—" without the unit. The widget SHALL update when the value or unit changes or the entity is loaded later.

#### Scenario: Custom label wins over item text
- **WHEN** a sensor item has text "Living" and `show_label` on, and the entity's `custom_label` is "Room temp"
- **THEN** the label reads "Room temp"

#### Scenario: Unit hidden
- **WHEN** `show_unit` is off for a sensor reporting 45 with unit %
- **THEN** the value reads "45 " without the unit

## ADDED Requirements

### Requirement: Sensor unit
The entity tile, the sensor's screen and the sensor item of an activity page SHALL show the same unit: the reported `unit` attribute, otherwise the option `custom_unit`, otherwise the default unit of the device class; an empty text counts as none. `custom_unit` SHALL NOT be used for a binary, date, duration or timestamp sensor.

#### Scenario: Unit defined by the integration
- **WHEN** a custom sensor with the option `custom_unit` "kHz" reports 48 without `unit` attribute
- **THEN** its tile, its screen and a sensor item show "48 kHz"

#### Scenario: Reported unit wins
- **WHEN** a power sensor with the option `custom_unit` "MW" reports 1.5 with `unit` "kW"
- **THEN** it is shown as "1.5 kW"

### Requirement: Default unit of a sensor
The default unit SHALL be % for battery and humidity, A for current, kWh for energy, W for power, °C for temperature, V for voltage and s for duration, and empty for every other device class.

#### Scenario: Power without a unit
- **WHEN** a power sensor without `unit` attribute and without `custom_unit` option reports 45
- **THEN** it is shown as "45 W"
