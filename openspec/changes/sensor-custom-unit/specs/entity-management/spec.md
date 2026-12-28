## MODIFIED Requirements

### Requirement: Options that follow an update
The options that follow an entity change event SHALL be: switch `readable`; light `color_temperature_steps`; media player `volume_steps` and `simple_commands`; climate `temperature_unit`, `fan_modes`, `min_temperature`, `max_temperature` and `target_temperature_step`; sensor `custom_label`, `custom_unit`, `native_unit`, `min_value`, `max_value` and `decimals`.

#### Scenario: Climate unit changed
- **WHEN** an entity change event delivers `temperature_unit` `FAHRENHEIT` for a climate entity shown in °C
- **THEN** its temperatures are labelled °F without reloading the entity

#### Scenario: Sensor unit changed
- **WHEN** an entity change event delivers `custom_unit` `kWh` for a sensor that reports no `unit`, shown on an activity page
- **THEN** the sensor widget shows the value with kWh
