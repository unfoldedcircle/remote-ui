## ADDED Requirements

### Requirement: HOME in the fullscreen web view
HOME SHALL have no `pass` action: a `pass` for HOME SHALL be ignored like an invalid action. With another action than
the function `home`, a long press of HOME SHALL close the web view and the screen it was opened on, whatever HOME's
action, and a short press SHALL run HOME's action at its release: a key is pressed and released then, and a held HOME
SHALL NOT repeat. With `home`, HOME SHALL act at its press.

#### Scenario: HOME sent to the page
- **WHEN** HOME is mapped to the key `BrowserHome` and the user presses and releases HOME in a fullscreen web view
- **THEN** the page receives a keydown and a keyup with `key` `BrowserHome` at the release, and the web view stays open

#### Scenario: Long press of HOME
- **WHEN** HOME is mapped to the key `BrowserHome` and the user holds HOME in a fullscreen web view opened on top of an
  activity
- **THEN** the page receives no key, the web view and the activity screen close and the home screen is shown

#### Scenario: Pass for HOME
- **WHEN** a web view's `buttons` option maps HOME to `pass`
- **THEN** HOME has the action of the global setting in that web view

## MODIFIED Requirements

### Requirement: Fullscreen web view keys and controls
The fullscreen web view SHALL cover the screen. With `show_navigation` it SHALL show Back, Forward, Reload and Close.
POWER, VOICE and every button the button mapping does not name SHALL keep the button mapping of the screen below;
opened from a profile page, POWER SHALL do what it does on the main screen. Every other button of the remote, HOME
included, SHALL have the action of the button mapping of the fullscreen web view.

#### Scenario: Volume on top of an activity
- **WHEN** a web view is shown fullscreen on top of an activity whose VOLUME_UP is mapped to its receiver, and neither
  the web view nor the global setting changes VOLUME_UP
- **THEN** VOLUME_UP zooms the page one level and the receiver's volume does not change

#### Scenario: Other buttons on top of an activity
- **WHEN** a web view is shown fullscreen on top of an activity whose MUTE is mapped to its receiver
- **THEN** MUTE mutes the receiver

#### Scenario: POWER on a profile page
- **WHEN** an activity is running and the user presses POWER in a fullscreen web view opened from a profile page
- **THEN** the "Turn off" menu of the running activities opens over the web view

#### Scenario: HOME
- **WHEN** the user presses HOME in a fullscreen web view opened on top of an activity, and neither the web view nor
  the global setting changes HOME
- **THEN** the web view and the activity screen close and the home screen is shown

### Requirement: Buttons of the button mapping
The button mapping of the fullscreen web view SHALL name the buttons of the remote model: BACK, HOME, DPAD_UP,
DPAD_DOWN, DPAD_LEFT, DPAD_RIGHT, DPAD_MIDDLE, VOLUME_UP, VOLUME_DOWN, CHANNEL_UP, CHANNEL_DOWN, MUTE, PREV, PLAY and
NEXT, and STOP, RECORD and MENU on the Remote 3, RED, GREEN, YELLOW and BLUE on the Remote Two and in the desktop
simulator. A button of the other model SHALL NOT be mapped.

#### Scenario: A button of the other model
- **WHEN** the global setting maps RED to the key `ColorF0Red` and a Remote 3 shows a web view on top of an activity
  that maps RED
- **THEN** RED keeps the activity's mapping

### Requirement: Default actions of the buttons
Without an action of the web view or of the global setting, the d-pad SHALL send the keys `ArrowUp`, `ArrowDown`,
`ArrowLeft` and `ArrowRight`, DPAD_MIDDLE the key `Enter`, MENU the key `ContextMenu`; BACK SHALL have the function
`close`, HOME the function `home`, VOLUME up and down `zoom_in` and `zoom_out`, CHANNEL up and down `page_up` and
`page_down`, and every other button `pass`.

#### Scenario: The d-pad by default
- **WHEN** the user presses DPAD_DOWN in a fullscreen web view
- **THEN** the page receives a keydown and a keyup with `key` and `code` `ArrowDown`

### Requirement: Function action of a button
A button with a `function` action SHALL run the web view function: `zoom_in`, `zoom_out`, `zoom_reset`; `scroll_up` and
`scroll_down` a small step; `page_up` and `page_down` a screen; `top` and `bottom`; `back` and `forward` when there is
history; `back_or_close`, which closes on the first page; `reload`, `stop`, `close`; `home`, which closes the web view
and the screen it was opened on; `toggle_navigation`, the navigation bar for the visit; `focus_next` and
`focus_previous`, like Tab and Shift+Tab; `none` nothing.

#### Scenario: Back or close on the first page
- **WHEN** BACK is mapped to `back_or_close` and the fullscreen web view shows its start page without history
- **THEN** BACK closes the web view

#### Scenario: Toggle the navigation
- **WHEN** a button with `toggle_navigation` is pressed in a web view without `show_navigation`
- **THEN** the navigation bar shows, and the entity's `show_navigation` stays as it is

#### Scenario: Home from another button
- **WHEN** MUTE is mapped to `home` and the user presses MUTE in a fullscreen web view opened on top of an activity
- **THEN** the web view and the activity screen close and the home screen is shown
