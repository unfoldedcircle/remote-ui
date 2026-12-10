## ADDED Requirements

### Requirement: Color wheel widget on activity pages
A color wheel item SHALL show the hue and saturation wheel of the light colour page for its light: red at the top, the hue growing counter-clockwise, white in the centre and full saturation at the rim, always at full brightness. A knob filled with the light's colour SHALL sit at the angle of its hue and the distance of its saturation. The item SHALL take no key focus; the keys keep the activity's button mapping.

#### Scenario: Red light
- **WHEN** a color wheel item is bound to a light that reports `hue` 0 and `saturation` 255
- **THEN** the knob is red and sits on the rim at the top of the wheel

#### Scenario: Dimmed light
- **WHEN** the light of a color wheel item is on with a low brightness
- **THEN** the wheel is drawn at full brightness

### Requirement: Color wheel widget label and layout
The label of a color wheel item SHALL follow the label rules of the slider widget, on one line, centred above the wheel, or below it with `label_position` `bottom`; another `label_position` SHALL be `top`. The wheel SHALL take the largest square that fits beside the label, centred in the item, inset by half the knob, which is 36 px on a square narrower than 280 px and 48 px otherwise and grows by 12 px while dragged.

#### Scenario: Name as label
- **WHEN** a color wheel item has `show_name` true and the text "Ceiling"
- **THEN** the entity name is shown above the wheel

#### Scenario: Unknown position
- **WHEN** a color wheel item has the `label_position` `left`
- **THEN** the label is shown above the wheel

#### Scenario: Wide item
- **WHEN** a color wheel item is 4 × 2 cells
- **THEN** the wheel is a circle centred in the item and the room beside it stays empty

### Requirement: Color wheel widget touch
The square around the wheel SHALL be the touch area of a color wheel item. A press SHALL move the knob to the colour under the finger and a drag SHALL move it along; a point outside the rim SHALL pick the nearest colour on the rim. A touch that starts on the square SHALL NOT swipe the page. The release SHALL play the haptic click.

#### Scenario: Tap
- **WHEN** the user taps the left edge of the wheel without moving
- **THEN** the knob jumps there and `light.on` with `hue` 90 and `saturation` 255 is sent

#### Scenario: Corner of the square
- **WHEN** the user drags the knob into a corner of the touch area, outside the rim
- **THEN** the knob stays on the rim and the colour sent has `saturation` 255

### Requirement: Color wheel widget command
A color wheel item SHALL send `light.on` with `hue` (0 to 359) and `saturation` (0 to 255) only, never `brightness`: on release, or with `update_mode` `live` also every 200 ms while dragging. Another `update_mode` SHALL be `on_release`. A colour already sent SHALL NOT be sent again on release.

#### Scenario: On release
- **WHEN** the user drags the knob of a color wheel item for one second and releases it
- **THEN** one `light.on` with the colour at the release is sent

#### Scenario: Live
- **WHEN** the user drags the knob of a live color wheel item for one second
- **THEN** `light.on` is sent at most every 200 ms and once more on release

#### Scenario: Light off
- **WHEN** the user picks a colour on the wheel of a light that is off
- **THEN** `light.on` with the colour is sent and the light switches on

### Requirement: Color wheel widget feedback
A color wheel item SHALL show the picked colour at once and then follow the light's reported `hue` and `saturation`. It SHALL show the light's colour again when the light does not confirm within 3 s or the command fails.

#### Scenario: Confirmed
- **WHEN** the user picks a colour and the light reports it one second later
- **THEN** the knob stays on the picked colour

#### Scenario: No confirmation
- **WHEN** the light of a color wheel item reports no change for 3 s after a colour was sent
- **THEN** the knob returns to the light's last reported colour

#### Scenario: Changed elsewhere
- **WHEN** the colour of the light is changed from another client
- **THEN** the knob moves to the new colour

### Requirement: Color wheel widget states
A color wheel item SHALL draw the wheel at 35 % opacity with a grey knob ring while its light is off and at full opacity while on. Without a reported `hue` or `saturation` it SHALL show no knob and still accept a touch. An unavailable light SHALL show the red mark, the label at 50 % and the wheel at 15 % without a knob, and refuse a touch with a notification. A light without the `color` feature SHALL show the red mark and the wheel at 40 % without a knob and send nothing.

#### Scenario: Colour not reported
- **WHEN** the light of a color wheel item has not reported its `saturation`
- **THEN** the wheel shows no knob, and a touch shows the knob at the picked colour and sends it

#### Scenario: Unavailable light
- **WHEN** the user touches a color wheel item whose light is unavailable
- **THEN** no command is sent and a notification says the light is unavailable

#### Scenario: Light without colour
- **WHEN** a color wheel item is bound to a light whose features lack `color`
- **THEN** it shows the red mark and the wheel at 40 % opacity, and a touch sends nothing
