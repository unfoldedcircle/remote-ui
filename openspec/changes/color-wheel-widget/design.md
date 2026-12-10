## Context

Current state at `d06c7fc`:

- **Item types.** `Activity.qml:127-286` creates one component per item type in a `switch`: text
  and icon (`:130`), media_player (`:158`), sensor (`:174`), select (`:187`), slider (`:199`),
  number (`:224`), toggle (`:240`), webview (`:260`). Another type is logged and skipped. Remote
  entity pages (`Remote.qml`) render text, icon and toggle items only.
- **Page widgets.** `SliderWidget.qml` (997 lines) sends a value on release or, in `live` mode,
  from a 200 ms repeating timer while dragging (`:440-453`), shows the dragged value at once and
  falls back to the entity value after 3 s (`:455-461`), refuses a drag on an unavailable entity
  with a notification (`:147-161`), and keeps a touch from swiping the page with
  `preventStealing` (`:761`). `ToggleWidget.qml` (296 lines) fetches the features of its entity
  once before it judges a feature missing and shows the red mark top right for an unavailable
  entity or a missing feature; `ToggleFeature` (`src/ui/entity/toggleFeature.*`) holds its rules
  as a QML singleton. `Base::commandResult` (`entity.h:193`) reports a failed command to QML.
- **Light colour.** `Light` keeps `hue` and `saturation` and exposes them as `color`
  (`QColor::setHsv(hue, saturation, 255)`) with `colorKnown` once both were reported
  (`light.cpp:238-248`). `Light::setColor()` (`light.cpp:105`) sends `on` with `hue` and
  `saturation`.
- **Detail page wheel.** `LightColorWheel` (`light.cpp:250-327`), a `QQuickPaintedItem`, paints the
  440 px wheel point by point on every paint (about 194 000 `drawPoint` calls), and
  `getPosition()` searches the painted geometry pixel by pixel for the colour to place the picker.
  `Color.qml` uses it with a 60 px picker. It is fine for one screen, too slow for several page
  widgets.
- **Keys.** The items of an activity page take no focus; the keys belong to the button mapping
  (ADR 0007).

## Goals / Non-Goals

**Goals:** the color wheel item of proposal.md, with its configuration defaults, its geometry and
its command unit tested.

**Non-Goals:**

- No change of the light detail page or `LightColorWheel`; it may move to the new drawing in a
  later change.
- No brightness control, no colour temperature, no style options.
- No color wheel on a remote entity's page; the core does not allow the item there.
- No key handling in the widget, no focus on page items.

## Decisions

### D1: Geometry, configuration and command are C++

`entity::ColorWheel`, a QML singleton like `ToggleFeature`, holds no state and answers: the item
settings with their defaults (`config`), whether the entity is a light with the `color` feature
(`support`: `Supported`, `Unsupported`, `FeaturesUnknown`), what the wheel shows of a light
(`state`: on, colour known, hue, saturation), the colour at a point and the point of a colour
(`pick`, `position`), the knob colour (`color`) and the command (`command`). Alternative: the
math and the defaults in the widget; rejected, they are logic without a test (ADR 0009,
ADR 0012).

### D2: The knob is placed from hue and saturation

Hue is the angle (0 at the top, counter-clockwise), saturation the distance from the centre,
linear to the rim, the geometry of `LightColorWheel`. `position()` is the inverse of `pick()`: a
picked colour confirmed by the light leaves the knob where it is (unit tested for every hue).
Alternative: `LightColorWheel::getPosition()`; rejected, it searches pixels and is approximate.

### D3: The wheel is drawn once per size with two gradients

`entity::ColorWheelDisc`, a `QQuickPaintedItem`, fills a circle with a `QConicalGradient` of the
hues (stops every 60°, between which the RGB values of a hue are linear, so the colours are
exact) and draws a `QRadialGradient` from opaque to transparent white over it, which blends each
point to the colour of its saturation at full value. The scene graph keeps the painted texture;
the item paints again only when its size changes, not when its opacity changes. Alternatives:
`QtGraphicalEffects` `ConicalGradient` (a shader per frame, a new module in the static build) and
a `ShaderEffect` (GLSL to maintain for OpenGL ES 2 and the software renderer); rejected for a
static picture. A unit test paints the disc and checks its colours against `position()` and
`color()`.

### D4: The square is the touch area, the knob stays inside it

The wheel takes the largest square beside the label, inset by half the knob, so the knob never
leaves the square. The square is one `MouseArea` with `preventStealing`, as the slider; a point
outside the rim is clamped to it. A press moves the knob at once (a tap without movement is a
pick), the release sends and plays the haptic click.

### D5: Sending follows the slider

`on_release` sends once on release; `live` also sends from a 200 ms repeating timer while
dragging, and the final colour on release unless it was just sent. The widget sends
`light.on` with `hue` and `saturation` through `EntityController.onEntityCommand`, the path of the
toggle, so `commandResult` reports a failure. `Light::setColor()` would send the same parameters
but goes through a `QColor` from QML; the singleton builds the parameters directly.

### D6: Optimistic colour with the slider's fallback

The picked colour is shown at once, and the wheel is shown on while dragging, since `on` switches
the light on. A colour report of the light shows the reported colour; a state report during the
3 s after sending updates only on / off, so a state reported before the colour doesn't move the
knob back. After 3 s without a report, or on a failed `light.on`, the widget shows the light's
colour again.

### D7: States

Off: wheel at 35 %, knob ring `textDisabled`. Colour unknown: no knob, a touch still picks.
Unavailable: the look of the other page widgets (red mark top right, label at
`ui.unavailableLabelOpacity`, wheel at `ui.unavailableOpacity`, no knob), a press is refused with
"%1 is unavailable" as on a slider. Unsupported (not a light, or no `color` feature): red mark,
wheel at `ui.disabledOpacity`, no knob, the touch area is disabled. As the toggle, the features
are fetched once (`get_entity`) when they are not loaded, and the item counts as supported until
they arrive.

### D8: Unknown values fall back

`label_position` other than `bottom` is `top`; `update_mode` other than `live` is `on_release`;
`show_name` other than boolean `true` is off (ADR 0018). An item without `color_wheel.entity_id`
is skipped with a log line, as a toggle item. The minimum size of 2 × 2 is the core's rule; a
smaller item is still drawn, with a small wheel.

## Risks / Trade-offs

Failure modes of the touched input ownership and Core-API command handling:

- [A page swipe starts on the wheel] → the touch belongs to the wheel (`preventStealing`); a swipe
  starts beside the square or on another item, as with a slider.
- [The entity is deleted while a colour is pending] → the widget drops its entity object and
  stops the timer, as the toggle does on `entityLoaded`.
- [The light reports intermediate colours of a live drag after the release] → the knob follows
  them and ends on the last report, as a live slider.
- [A brightness slider of the same light fails its `light.on` within 3 s] → the widget shows the
  light's colour again, which is still correct; the command names are the same.
- [The feature fetch never answers] → the widget stays shown as supported, as slider and toggle.
- [An older core without the item type] → not possible, UI and core ship together (ADR 0005).

Resource impact: per widget one texture of the wheel's size (a 3 × 3 wheel about 240 px, about
230 KB RGBA), painted once per size with two gradient fills, well within the memory budget for
the few wheels a page holds. While idle, nothing runs. While dragging, a pick is one `atan2`
and one `sqrt` per move event and a property update of the knob; the 200 ms live timer runs only
while dragging, the 3 s fallback timer once after a send. The command is sent in the release
handler, within the 20 ms budget. Binary size: one QML file and one small class. Measured on the
desktop only; negligible against the budgets.

## Migration Plan

None; the UI keeps no state. Verification target: the unit tests for `ColorWheel` and
`ColorWheelDisc`, and the desktop simulator (`UC_MODEL=DEV`) once the core-simulator contains the
`color_wheel` item; until then a desktop harness with a light entity and mocked controller (not
part of the change). The widget has no key handling, so a touch check is sufficient. The haptic
click and the drawing performance with several wheels on a page need a device.

## Open Questions

- The knob ring tokens: `textPrimary` on (the detail page's `offwhite`) and `textDisabled` off,
  where the design canvas shows white and a grey; to be confirmed by design.
