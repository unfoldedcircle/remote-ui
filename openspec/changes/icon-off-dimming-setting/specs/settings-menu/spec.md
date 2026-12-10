## MODIFIED Requirements

### Requirement: Immediate application of settings
Every switch and slider on the settings pages SHALL be sent to the core as soon as it is changed (sliders on release); there is no Save or confirmation. A rejected change SHALL show a warning notification with the core's message and keep the previous value. A setting the UI stores itself (see "Selection background setting", "Shrink paused artwork setting" and "Dim icons when off setting") SHALL be applied as soon as it is changed and is not sent to the core.

#### Scenario: Value changed by the core
- **WHEN** the core reports a configuration change
- **THEN** the page shows the new value

### Requirement: User interface page
The page SHALL offer switches: "Inverted button behavior" (short press opens the control screen, long press toggles); "Show battery percentage"; "Show battery indicator everywhere"; "Activities on pages" (activity bar in the page header); "Open activities started with the API"; "Zoom media image" (crop artwork instead of fit); "Coverflow in media browser"; followed by the "Selection background" slider (see "Selection background setting"), the "Shrink paused artwork" switch (see "Shrink paused artwork setting") and the "Dim icons when off" switch (see "Dim icons when off setting"), in this order.

#### Scenario: Activity bar toggled
- **WHEN** "Activities on pages" is switched
- **THEN** the activity bar appears or disappears in the page header

## ADDED Requirements

### Requirement: Dim icons when off setting
"User interface" SHALL end with a "Dim icons when off" switch ("Show the icons on the main screen dimmed while they are off."), on by default. While it is on, the tile icons on the main screen SHALL be dimmed as the tile rules say. While it is off, a tile icon SHALL be dimmed only while its entity is Unavailable, for every entity type. The UI SHALL store the switch on the remote and apply it at once to the tiles on screen; it is not sent to the core.

#### Scenario: Default
- **WHEN** the setting has never been changed and a light is Off
- **THEN** the switch is on and the light's tile icon is shown at 40 %

#### Scenario: Switch turned off
- **WHEN** the user turns "Dim icons when off" off
- **THEN** the tile icons of a light that is Off and an activity that is Off are shown at full opacity, and an Unavailable entity's icon stays at 40 %
