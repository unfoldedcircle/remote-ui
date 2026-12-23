## MODIFIED Requirements

### Requirement: Physical buttons on the detail screen
On the detail screen VOLUME_UP/VOLUME_DOWN SHALL send `volume_up`/`volume_down` and show the volume overlay; MUTE SHALL send `mute_toggle`; PLAY SHALL send `play_pause` and run the artwork icon animation; POWER SHALL turn the player on when Off and off otherwise; NEXT SHALL send `fast_forward` with the `fast_forward` feature and `next` otherwise; PREV SHALL send `rewind` with the `rewind` feature and `previous` otherwise. With the `dpad` feature DPAD_UP/DOWN/LEFT/RIGHT/MIDDLE SHALL send the `cursor_*` commands; with `context_menu` a long DPAD_MIDDLE press (800 ms) SHALL send `context_menu`; with `channel_switcher` CHANNEL_UP/DOWN send `channel_up/down`; with `color_buttons` RED/GREEN/YELLOW/BLUE send the `function_*` commands. With the `home` feature HOME SHALL send `home` instead of closing the screen; with `home` or `menu` BACK SHALL send `back` instead of closing the screen. Without those features BACK and HOME SHALL close the screen. For a media player with the feature `press_and_hold`, the buttons VOLUME_UP/DOWN, NEXT, PREV, DPAD_UP/DOWN/LEFT/RIGHT, CHANNEL_UP/DOWN, RED/GREEN/YELLOW/BLUE, HOME and BACK that send a command, and DPAD_MIDDLE without the `context_menu` feature, SHALL send nothing on the press: released before the first auto-repeat the button SHALL send its command once at the release; held, every auto-repeat SHALL send the command with `press` = true and the release SHALL send `media_player.stop_send` with `command` = the command. MUTE, PLAY and POWER SHALL always send once on the press. Opening the screen SHALL request the entity from the core so that features and attributes are current.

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
- **THEN** `cursor_down` is sent once on the press and nothing else
