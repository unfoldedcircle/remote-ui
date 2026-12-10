## Context

`ToggleWidget.qml` draws its mark as a `Components.Icon` anchored to the top right corner of the
item, outside the dimmed content. `SliderWidget.qml` had one inline mark per style;
`SensorWidget.qml` had one before the label, and its root was a `ColumnLayout`.

## Goals / Non-Goals

**Goals:** the sensor and slider mark in the same place as the toggle and the editor preview.

**Non-Goals:** select and number items; dimming rules; `UnavailableMark.qml` for these items.

## Decisions

### D1: One corner icon per item, like the toggle

The slider gets one `Components.Icon` on its root, anchored top right, visible on `marked`
(unavailable or unsupported). It is outside the content that is drawn at 0.4 opacity for an
unsupported feature, so it is never dimmed. `UnavailableMark.qml` is not used: it loads the
entity itself and knows nothing of an unsupported feature, which the slider already resolves.

### D2: The sensor's root becomes an `Item`

A `ColumnLayout` lays out all its children, so an anchored corner icon cannot be one of them
(`Layout.ignore` is Qt 6). The root is now an `Item` holding the former column (`anchors.fill`)
and the icon. The properties set by `Activity.qml` (position, size, entity, label options) are
unchanged.

## Risks / Trade-offs

- [The corner mark can overlap a long label or the value of a small item] → the same holds for
  the toggle and the editor preview; accepted.
