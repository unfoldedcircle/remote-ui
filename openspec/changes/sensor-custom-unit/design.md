## Context

At commit 94789d1 `Sensor::m_unit` holds the default unit of the device class until a reported unit
replaces it, so the two cannot be told apart. `getUnit()` returns it for the tile's state line and the
sensor screens. `SensorWidget.qml` chose between `customUnit` and `unit` itself.

The entity documentation of the Core-API (`doc/entities/entity_sensor.md`) says that the `unit`
attribute "takes precedence over the associated default unit in the `device_class` or the specified
`custom_unit` in the options", and that `custom_unit` is for a unit that can't change at runtime and is
then omitted in the events.

## Goals / Non-Goals

**Goals:** one unit for a sensor in every place, in the documented order.

**Non-Goals:** a unit override by the user (those are in `options.user`); unit conversion.

## Decisions

### D1: The reported unit wins over `custom_unit`

The reported unit belongs to the value it is sent with. `custom_unit` is set by the integration in the
entity definition and may be older: the Home Assistant integration sends both, and the unit of an
entity can be changed in Home Assistant. Alternative: `custom_unit` always wins, as the sensor item
did; rejected, it can label a value with a wrong unit.

### D2: The entity resolves the unit

`getUnit()` returns the resolved unit, so the tile, the sensor screens and the sensor item need no rule
of their own. The default unit gets its own member.

### D3: An empty reported unit counts as none

The option or the default unit is shown then, as in the web configurator.

## Risks / Trade-offs

- [An integration that sends a wrong `unit` and relied on `custom_unit` in the sensor item shows the
  reported unit now] → the documented behaviour; accepted.
- [An integration that sends an empty `unit` to hide the default unit shows the default] → such a sensor
  should use the `custom` device class; accepted.
