## MODIFIED Requirements

### Requirement: Level navigation
The settings SHALL have three levels (menu, page, sub page) shown one at a time without swipe gestures; the IP settings sub page opens sub pages of its own, which behave like it. Each page has a top navigation bar of 60 px with a back arrow and the page title (elided). BACK or the back arrow SHALL go back exactly one level and return the selection to the entry the page was opened from; HOME SHALL close the settings entirely.

#### Scenario: Page loaded
- **WHEN** a page finishes loading
- **THEN** it takes the input; a page with focus-navigated controls starts with its declared initial control focused

#### Scenario: Back from a page below the IP settings
- **WHEN** the user presses BACK on the "DNS servers" page
- **THEN** the IP settings page is shown with the "DNS servers" row selected

### Requirement: Immediate application of settings
Every switch and slider on the settings pages SHALL be sent to the core as soon as it is changed (sliders on release); there is no Save or confirmation, except on the IP settings pages, which are saved with "Save" (`network-ip-settings`). A rejected change SHALL show a warning notification with the core's message and keep the previous value. A setting the UI stores itself (see "Selection background setting" and "Shrink paused artwork setting") SHALL be applied as soon as it is changed and is not sent to the core.

#### Scenario: Value changed by the core
- **WHEN** the core reports a configuration change
- **THEN** the page shows the new value

#### Scenario: Switch on an IP settings page
- **WHEN** the user turns "IPv6" off on the "Advanced" page
- **THEN** no request is sent before "Save"
