## Context

At commit 64be068 `Base::updateFeatures()` replaces the features of an entity and emits `featuresChanged`.
The media controls bind `visible` and `enabled` to `entityObj.hasFeature(...)`. That is a function: QML
records no dependency for it, so the binding is evaluated once, when the control is created.

## Goals / Non-Goals

**Goals:** the media player controls follow the features without reopening the widget or screen.

**Non-Goals:** the light, cover and climate screens. They have the same kind of bindings, but the light
screen also builds its pages from the features when it opens; that needs a change of its own.

## Decisions

### D1: The entity has a `features` property

`features` notifies with the existing `featuresChanged`. A binding reads
`entityObj.features.includes(MediaPlayerFeatures.Shuffle)`. Alternative: a revision counter in every QML
file, as `SliderWidget.qml` has; rejected, each of the seven files would need the counter, a
`Connections` element and a reference to the counter in every binding.

### D2: Handlers keep `hasFeature()`

Code that runs on a tap asks at that moment and gets the current answer.

## Risks / Trade-offs

- [A button disappears under the finger] → the row is laid out again, as with any other change of the
  entity; accepted.
- [Every feature update evaluates the bindings again] → a few short list lookups, only for the controls
  that exist; accepted.
