## ADDED Requirements

### Requirement: Volume of web pages
The UI SHALL pass the web page volume of the core's configuration (device-configuration, "Speech and web page volume") to
the web view library, as a linear factor of the setting / 100, once the library is initialised, before the first web
view is created, and on every change, never as a reason to load the library. A library without a page volume SHALL get
no call. A refusal SHALL be logged once and SHALL NOT keep a web view from opening.

#### Scenario: First web view
- **WHEN** the core reports `webview_volume` 30 and the first web view opens
- **THEN** the library gets the volume 0.3 before the view is created

#### Scenario: Changed while a page plays
- **WHEN** the core reports a new `webview_volume` while a page plays sound
- **THEN** the library gets the new volume at once

#### Scenario: System without a page volume
- **WHEN** the library refuses the volume at its start and at two later changes
- **THEN** the log has one line about it, and web views open as before

### Requirement: Playback of hidden pages
The UI SHALL pass the core's `background_playback` to the web view library: allowed for `continue`; not allowed for
`pause`, for an unknown value and for a core without the setting. The times and rules are those of the volume of web
pages. Without it video and audio of a page pause while the page is not shown. A change SHALL apply to the pages loaded
after it.

#### Scenario: Continue
- **WHEN** the core reports `background_playback` `continue` and the first web view opens
- **THEN** the library is told to allow it before the view is created

#### Scenario: Unknown value
- **WHEN** the core reports a `background_playback` the UI does not know
- **THEN** the library is told not to allow it
