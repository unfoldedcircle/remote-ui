## ADDED Requirements

### Requirement: Speech and web page volume sliders
"Sound & Haptic" SHALL show, below "Sound effects volume", the sliders "Speech volume" and "Web page volume", 0 to 100.
Releasing one SHALL send its value and play no sound. "Speech volume" SHALL only be shown while the core reports the
setting, "Web page volume" only while the core reports it and the web view library has a page volume. A hidden row SHALL
leave no gap, and the d-pad SHALL pass over it.

#### Scenario: Web page volume changed
- **WHEN** the user releases the "Web page volume" slider at 25
- **THEN** the UI sends `set_sound_cfg` with `webview_volume` 25 only, and no Click plays

#### Scenario: Core without the settings
- **WHEN** the page opens with a core that reports neither volume
- **THEN** it shows "Sound effects", "Sound effects volume" and "Haptic feedback" only

#### Scenario: Library without a page volume
- **WHEN** the core reports both volumes and the web view library is older than 0.12.0 or missing
- **THEN** the page shows "Speech volume" and no "Web page volume"

### Requirement: Background playback switch
"Web view" SHALL show the switch "Background playback" below "Buttons", with the text "Pages keep playing video and audio
while the display is off or another screen covers the page." It SHALL be on for the core's `background_playback`
`continue`, else off. It SHALL only be shown while the core reports the setting and the web view library supports it.

#### Scenario: Switched on
- **WHEN** the user turns "Background playback" on
- **THEN** the UI sends `set_webview_cfg` with `background_playback` `continue` only, and the switch is on once the core
  answered

#### Scenario: Core without the setting
- **WHEN** the core's web view settings have no `background_playback`
- **THEN** the page shows its other rows and no "Background playback"
