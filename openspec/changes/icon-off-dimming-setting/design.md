## Context

`Base.qml` draws the icon of an entity tile at full opacity while `iconOn` is set and at 40 %
otherwise. Each entity type binds `iconOn` to its active states. The change
icon-and-page-background-dimming lit the activity icon in every state but Unavailable, and
dimmed climate and media player icons while Unavailable. The User interface settings page
already has a switch the UI stores itself: "Shrink paused artwork" (`ui/shrinkPausedArtwork`).

## Goals / Non-Goals

**Goals:** one switch for every entity type; the default keeps the dimming of the entities that
are off, the activity included.

**Non-Goals:** a setting per entity type; changing which states count as active.

## Decisions

### D1: One helper decides the icon opacity

`iconLit(active, unavailable)` in `Base.qml` returns `!unavailable && (active ||
!Config.dimOffIcons)`. Every entity type keeps its own active states and passes its own
Unavailable state; the setting is read in one place, so the bindings follow a change at once.

### D2: The default dims an activity only while it is Off

With the switch on, an activity counts as active in every state but Off, like a climate or media
player entity: a running, failed or completed activity is lit. Before the change
icon-and-page-background-dimming it was lit only while On. The fixes of that change for
unavailable climate and media player icons stay.

### D3: No unit test

The change is a `Config` property in the pattern of `shrinkPausedArtwork` and a QML binding; it
has no new C++ logic to test (ADR 0009, ADR 0012). It is checked in the desktop simulator.

## Risks / Trade-offs

- [Default dims activities again] → Users who preferred the lit icons turn the switch off.

## Migration Plan

Verification in the desktop simulator (`UC_MODEL=DEV`): the setting is local and model
independent, the tile drawing is the same on both models. No d-pad change beyond one more
switch on a settings page, checked with the keypad in the simulator.
