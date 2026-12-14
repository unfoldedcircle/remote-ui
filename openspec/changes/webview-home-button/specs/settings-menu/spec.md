## MODIFIED Requirements

### Requirement: Web view buttons page
"Buttons" on the "Web view" page SHALL open, on the whole screen, the list of the buttons of the remote model that the
button mapping of the fullscreen web view names, in the order of the remote, each with its action under its name. A
text below the list SHALL say that a long press of HOME always closes the web page. BACK and the arrow of its title bar
SHALL return to the "Web view" page with the selection on "Buttons".

#### Scenario: The buttons of a Remote 3
- **WHEN** the user opens "Buttons" on a Remote 3
- **THEN** the list shows Back, Home, the d-pad, OK, the volume, channel and media buttons, Stop, Record and Menu, and
  no colour button, POWER or VOICE

#### Scenario: Whole texts
- **WHEN** every button has its longest action, such as "Show or hide navigation" or "Sends MediaTrackPrevious", on the
  480 px panel
- **THEN** no title or action is cut off

### Requirement: Changing a button
OK or a tap on a button of the buttons page SHALL open the list of its actions: "Normal function" (`pass`, not for
HOME), the web view functions, and "Send key to page", which SHALL open the list of the keys. Both lists SHALL start on
the current choice and mark the default. A choice SHALL be sent to the core at once, with that button only, and the row
SHALL show the core's answer; a change the core reports SHALL show at once.

#### Scenario: A key for CHANNEL up
- **WHEN** the user picks "Send key to page" for "Channel up" and then `ChannelUp`
- **THEN** the UI sends `set_webview_cfg` with `buttons` `CHANNEL_UP` `{"action": "key", "key": "ChannelUp"}` only, and
  the row reads "Sends ChannelUp" once the core answered

#### Scenario: The actions of HOME
- **WHEN** the user opens the list of the actions of "Home"
- **THEN** the list has no "Normal function", and "Go to the home screen" is marked as the default
