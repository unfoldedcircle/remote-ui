## Context

`MediaComponent.qml` is the media widget of an activity page and of the activity bar on the
pages. Its controls row has shuffle, repeat, browse and sources buttons. Browse and sources are
hidden without their feature, shuffle and repeat are not. The row height (80 px once the widget
is at least 320 px tall) is always taken from the artwork.

## Decisions

### D1: Missing means shown

`showControls` is `false` only for `media_player.show_controls === false`. A missing object, a
missing field or a value that is not a boolean shows the row: every widget saved before the
setting existed keeps its row, and the UI tolerates values it does not know (ADR 0018).

### D2: The row height follows its buttons

The row takes its height only when `showControls` is set and at least one button is visible.
The same feature checks drive the button visibility and the row height, so they cannot disagree.

### D3: The activity bar follows the widget it shows

The activity bar takes the entity of the activity's media widget unless the touch slider names
another entity. It takes the widget's `show_controls` from the same item. With a touch slider
entity there is no widget to take it from, and the row is shown.

### D4: No unit test

The change is a QML binding on an item field and on entity features that are already tested in
C++ (`hasFeature`). It has no new C++ logic (ADR 0009, ADR 0012). It is checked in the simulator.
