## MODIFIED Requirements

### Requirement: Physical buttons on the detail screen
On the detail screen VOLUME_UP/VOLUME_DOWN SHALL send `volume_up`/`volume_down` and show the volume overlay; MUTE SHALL send `mute_toggle`; PLAY SHALL send `play_pause` and run the artwork icon animation; POWER SHALL turn the player on when Off and off otherwise; NEXT SHALL send `fast_forward` with the `fast_forward` feature and `next` otherwise; PREV SHALL send `rewind` with the `rewind` feature and `previous` otherwise. With the `dpad` feature DPAD_UP/DOWN/LEFT/RIGHT/MIDDLE SHALL send the `cursor_*` commands; with `context_menu` a long DPAD_MIDDLE press (800 ms) SHALL send `context_menu`; with `channel_switcher` CHANNEL_UP/DOWN send `channel_up/down`; with `color_buttons` RED/GREEN/YELLOW/BLUE send the `function_*` commands. With the `home` feature HOME SHALL send `home` instead of closing the screen; with `home` or `menu` BACK SHALL send `back` instead of closing the screen. Without those features BACK and HOME SHALL close the screen. A button SHALL be tapped and held as specified in "A held button is decided by the receiving entity" and "Power commands are always a tap" in `entity-commands`, MUTE and PLAY included; POWER SHALL send its command once, at the release. HOME and BACK SHALL send their command once per press, because a long press of them closes the screen. DPAD_MIDDLE SHALL be held only without the `context_menu` feature. Opening the screen SHALL request the entity from the core so that features and attributes are current.

#### Scenario: BACK on a streaming box with menu feature
- **WHEN** the user presses BACK on the screen of a player with the `menu` feature
- **THEN** `media_player.back` is sent and the screen stays open; the ✕ closes it

#### Scenario: NEXT without fast forward
- **WHEN** the user presses NEXT on a player without the `fast_forward` feature
- **THEN** `media_player.next` is sent

#### Scenario: Held D-pad key of a press-and-hold media player
- **WHEN** the user holds DPAD_DOWN on the detail screen of a media player with the features `dpad` and `press_and_hold`
- **THEN** nothing is sent on the press, `media_player.cursor_down {press: true}` is sent per auto-repeat and `media_player.stop_send {command: "media_player.cursor_down"}` on release

#### Scenario: Tap on a D-pad key of a press-and-hold media player
- **WHEN** the user briefly presses DPAD_DOWN on the detail screen of a media player with the features `dpad` and `press_and_hold`
- **THEN** `media_player.cursor_down` is sent once at the release

#### Scenario: Enter key with a context menu
- **WHEN** the user holds DPAD_MIDDLE for 800 ms on the detail screen of a media player with the features `dpad`, `context_menu` and `press_and_hold`
- **THEN** `context_menu` is sent, and neither a command with `press` nor a stop command

#### Scenario: Held key without press_and_hold
- **WHEN** the user holds DPAD_DOWN on the detail screen of a media player with the feature `dpad` and without `press_and_hold`
- **THEN** nothing is sent on the press, `media_player.cursor_down {press: true}` per auto-repeat and `media_player.stop_send {command: "media_player.cursor_down"}` on release

#### Scenario: Held MUTE
- **WHEN** the user holds MUTE on the detail screen
- **THEN** a media player without `press_and_hold` gets `media_player.mute_toggle` once at the release, and one with it gets `media_player.mute_toggle {press: true}` per auto-repeat and the stop command on release

#### Scenario: Held NEXT
- **WHEN** the user holds NEXT on the detail screen of a media player without `press_and_hold`
- **THEN** `media_player.fast_forward` repeats if the player has the `fast_forward` feature, otherwise `media_player.next` is sent once at the release

### Requirement: Media browser opening and navigation
The browse button (or a long press on the media widget artwork of an activity page) SHALL open the media browser as a popup sliding up over 300 ms and request `browse_media` for the root with `paging` {limit 20, page 1}. The header SHALL read "Browse" at the root and the container title deeper, with a ✕ at the root and ← deeper. Tapping an item with `can_browse` SHALL push a new level and request `browse_media` with the item's `media_id` and `media_type` and `paging` {limit 20, page 1}; an item with `can_play` but not `can_browse` SHALL be played. BACK SHALL hide the keyboard if it is up, else leave search mode, else go one level up, else close the browser; HOME SHALL close it. DPAD_UP/DOWN SHALL move the selection, DPAD_MIDDLE SHALL open or play the selected item. PLAY SHALL send `play_pause` and VOLUME_UP/DOWN SHALL send `volume_up/down` and show the volume overlay while the browser is open; held, they SHALL behave as on the detail screen, and closing the browser SHALL end the hold.

#### Scenario: Open a folder
- **WHEN** the user taps a browsable item titled "Albums"
- **THEN** a new level titled "Albums" slides in and its first page is requested

#### Scenario: BACK at the root
- **WHEN** the user presses BACK at the root with no search active
- **THEN** the browser closes
