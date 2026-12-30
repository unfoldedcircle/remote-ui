## ADDED Requirements

### Requirement: Speech and web page volume
The UI SHALL read the volume of the spoken answers (`speech_volume`) and of the web pages (`webview_volume`), 0 to 100,
from the `sound` section of the configuration and of `configuration_change`. Neither SHALL depend on the sound effects
switch and volume. While the core reports no such setting the UI SHALL use 80 and SHALL NOT offer the setting.

#### Scenario: Core without the settings
- **WHEN** the core's `sound` section holds only `enabled` and `volume`
- **THEN** spoken answers and web pages play at 80, and the settings show neither volume

#### Scenario: Changed in the web configurator
- **WHEN** the core reports a `configuration_change` with `speech_volume` 20
- **THEN** the "Speech volume" slider and the next spoken answer follow it

### Requirement: Sound settings are sent one by one
A change of a sound setting SHALL send `set_sound_cfg` with that setting only: `enabled`, `volume`, `speech_volume` or
`webview_volume`. To a core that reports no `speech_volume`, which takes the section only whole, `enabled` and `volume`
SHALL be sent together. A volume that could not be changed SHALL show "Error setting sound volume: <core message>".

#### Scenario: One sound setting
- **WHEN** the user releases the "Speech volume" slider at 40
- **THEN** the UI sends `set_sound_cfg` with `speech_volume` 40 only

#### Scenario: Sound effects volume with an older core
- **WHEN** the core reports no `speech_volume` and the user sets the sound effects volume to 25
- **THEN** the UI sends `set_sound_cfg` with `volume` 25 and the current `enabled`

### Requirement: Settings that share a core command
These settings SHALL always be sent together with the current values of their siblings: display brightness and auto
brightness (`set_display_cfg`); button brightness and auto (`set_button_cfg`); wakeup sensitivity, display-off and standby
(`set_power_saving_cfg`); check-for-updates and auto-update (`set_software_update_cfg`); Bluetooth, WiFi, WoWLAN, band and
scan interval (`set_network_cfg`); microphone, assistant, profile and speech response (`set_voice_control_cfg`).

#### Scenario: Display brightness
- **WHEN** the user sets the display brightness to 60 while auto brightness is on
- **THEN** the UI sends `set_display_cfg` with the brightness 60 and auto brightness on

## MODIFIED Requirements

### Requirement: Settings are written through the core and applied on success
Every core-backed setting SHALL be sent to the core first and only be applied locally after a success response (200/201). On failure the value SHALL stay unchanged and a warning notification "Error setting <setting>: <core message>" SHALL be shown. Setting a value equal to the current one SHALL NOT send a request.

#### Scenario: Core rejects a value
- **WHEN** the user moves the display brightness slider and the core answers with an error
- **THEN** the slider snaps back to the previous value and "Error setting display config: …" is shown

#### Scenario: Unchanged toggle
- **WHEN** a toggle is set to the value it already has
- **THEN** no request is sent
