## Context

The sensor, select, slider and number items draw the red link-slash (`ui.unavailableMarkSize`)
before their label; the toggle item draws it in its top right corner, 10 px from the edges, as
the web configurator's page preview does for every widget. Text and icon buttons
(`ButtonIcon.qml`), the media widget (`MediaComponent.qml`) and the web view widget
(`WebViewWidget.qml`) have no label row to put it in.

## Goals / Non-Goals

**Goals:** the same mark in the same place as the page preview, for the widgets of an activity
page that had none.

**Non-Goals:** dimming these widgets' content; moving the mark of the sensor, select, slider and
number items; the buttons of a remote entity's pages.

## Decisions

### D1: One mark component that finds its entity itself

`UnavailableMark.qml` takes an entity id, resolves the entity with `EntityController.get`, loads
it when it is not loaded yet, and follows `entityLoaded`, like the other page widgets. It is
visible while the entity is loaded and not enabled, the definition the other page widgets use.
Each widget declares it last, so it is drawn above the widget's content. One component keeps
the size, colour and position in one place.

Alternative: a mark drawn by `Activity.qml` over each item. Rejected: the item would not own
it, and a rebuilt page would have to track two objects per item.

### D2: A button is marked by its command entity

`ButtonIcon` gets an optional `markEntityId`; `Activity.qml` passes the entity of the item's
`command`. Other uses of `ButtonIcon`, among them the pages of a remote entity, pass nothing and
show no mark.

### D3: No unit test

No C++ logic changes; the mark is a QML binding on the entity's `enabled` property, which the
existing entity tests cover (ADR 0009 asks for tests of new logic).

## Risks / Trade-offs

- [The mark covers a corner of a button's icon or text on a small item] → the mark is 30 px in
  a corner; the icon and text of a button are centred.
- [A button whose command entity is not an included entity] → it is loaded and marked like any
  other; a deleted entity is never loaded and shows no mark.
