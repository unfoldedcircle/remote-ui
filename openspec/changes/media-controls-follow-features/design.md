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

### D3: One way out of the search

The ✕, BACK and the loss of `search_media` all call `leaveSearch()`. With `browse_media` it reloads the root,
as before; without it there is nothing to show and the browser closes. Alternative: stay on an empty root;
rejected, it would read "No results" with nothing to do but close it. The Flutter app closes it as well.

A browser that is not searching stays as it is when the features change: the level shown is still valid, and
opening the keyboard or closing the browser under the user's finger would be worse.

## Risks / Trade-offs

- [A search result that can be browsed still sends `browse_media` when it is tapped, also for a player that
  can only be searched] → such a player should not report `can_browse`; not changed here.
- [A button disappears under the finger] → the row is laid out again, as with any other change of the
  entity; accepted.
- [Every feature update evaluates the bindings again] → a few short list lookups, only for the controls
  that exist; accepted.
