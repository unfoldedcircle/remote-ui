## Why

An integration can define the unit of a sensor once, in the option `custom_unit`, and omit it in the
events. The remote showed this unit only in the sensor item of an activity page: the entity tile and
the sensor's screen showed the value without a unit. The sensor item in turn preferred `custom_unit`
over the reported `unit`, while the entity documentation of the Core-API gives the reported unit
precedence.

## What Changes

- Every place that shows a sensor uses the same unit: the reported `unit`, else `custom_unit`, else
  the default unit of the device class. An empty text counts as none.
- `custom_unit` is not used for a binary sensor, as it already is not for a date, duration or
  timestamp sensor.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `entity-detail-controls`: "Sensor device classes and units" and "Sensor widget on activity pages";
  new requirements "Sensor unit" and "Default unit of a sensor", split off from them. The place of the
  unavailable mark is left to "Unavailable look of page widgets".
- `entity-management`: "Options that follow an update" (scenario "Sensor unit changed").

## Impact

- `src/ui/entity/sensor.h`, `src/ui/entity/sensor.cpp`, `src/qml/components/SensorWidget.qml`.
- `test/ui/test_sensor_entity.cpp`, `CHANGELOG.md`.
- Remote Two and Remote 3. No core version dependency: the core already delivers the option.
