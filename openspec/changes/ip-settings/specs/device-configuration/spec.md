## MODIFIED Requirements

### Requirement: Settings are written through the core and applied on success
Every core-backed setting SHALL be sent to the core first and only be applied locally after a success response (200/201). On failure the value SHALL stay unchanged and a warning notification "Error setting <setting>: <core message>" SHALL be shown. Setting a value equal to the current one SHALL NOT send a request. The IP settings are the exception (`network-ip-settings`): a change the core accepts with 202 is applied when the core reports its outcome, and a refusal is shown on the form.

#### Scenario: Core rejects a value
- **WHEN** the user moves the display brightness slider and the core answers with an error
- **THEN** the slider snaps back to the previous value and "Error setting display config: …" is shown

#### Scenario: Unchanged toggle
- **WHEN** a toggle is set to the value it already has
- **THEN** no request is sent

#### Scenario: IP settings accepted with 202
- **WHEN** the user saves a static address and the core answers 202
- **THEN** the stored mode shown by the UI changes only when the core reports the change as applied

## ADDED Requirements

### Requirement: Display, button and sound settings are sent with their siblings
Settings that share one core command SHALL always be sent together with the current values of their siblings: display brightness + auto brightness via `set_display_cfg`; button brightness + auto via `set_button_cfg`; sound enabled + volume via `set_sound_cfg`.

#### Scenario: One of two display settings changed
- **WHEN** the user turns "Auto brightness" off
- **THEN** `set_display_cfg` is sent with the new auto brightness value and the current display brightness

### Requirement: Power, update, network and voice settings are sent with their siblings
Settings that share one core command SHALL always be sent together with the current values of their siblings: wakeup sensitivity + display-off + standby via `set_power_saving_cfg`; check-for-updates + auto-update via `set_software_update_cfg`; Bluetooth + WiFi + WoWLAN + band + scan interval via `set_network_cfg`; microphone + assistant + profile + speech response via `set_voice_control_cfg`.

#### Scenario: WiFi switched off
- **WHEN** the user turns "WiFi" off
- **THEN** `set_network_cfg` is sent with the new WiFi value and the current Bluetooth, WoWLAN, band and scan interval values

#### Scenario: IP settings sent alone
- **WHEN** the user saves the IP settings
- **THEN** `set_network_cfg` is sent with the changed IP fields of `wifi` only, without Bluetooth, WiFi, WoWLAN, band and scan interval
