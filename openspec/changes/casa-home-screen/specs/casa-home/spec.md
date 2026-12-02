## ADDED Requirements

### Requirement: The home page
The first page of a profile MAY be the home page: a main page whose header draws the time large over
the page's background image. The setting "Home clock" in Display & Brightness SHALL turn it on, off by
default. The home page is an ordinary main page in every other way: its tiles are the page's items,
its menu is the page menu, and it is reordered, renamed and swiped like any other page.

#### Scenario: Home clock off
- **WHEN** "Home clock" is off
- **THEN** every page, the first one included, looks exactly as it does before this change

#### Scenario: Home clock on, not the first page
- **WHEN** "Home clock" is on and the current page is not the profile's first page
- **THEN** that page's header draws no large clock and the status bar's clock is shown

#### Scenario: A page is moved to the front
- **WHEN** the pages are reordered so that another page is first
- **THEN** the large clock moves with the position, not with the page that had it

### Requirement: The large clock
The large clock SHALL show hours and minutes from the time source the status bar reads, with the hour
counted by `Config.clock24h` and the meridiem never spelled. It SHALL be drawn as the design system's
clock role, `display(150)` Light, centred horizontally in the header's upper part over the background
image and above its dimming.

#### Scenario: The minute changes
- **WHEN** the minute changes
- **THEN** the large clock and the status bar's clock change together, from the one time source

#### Scenario: Twelve-hour clock
- **WHEN** "24-hour clock" is off
- **THEN** the large clock counts the hour from twelve and shows no meridiem, so a quarter past nine
  in the evening reads "9:15"; the status bar's clock keeps its meridiem

#### Scenario: The widest time
- **WHEN** the time is the widest the clock can show ("00:00")
- **THEN** it is drawn in full inside the 20 px gutter, elided at neither end

#### Scenario: No time yet
- **WHEN** the UI has started but has no time from the system yet
- **THEN** the header shows the background image with no clock and no placeholder, and the clock
  appears when the time arrives

#### Scenario: Reorder mode
- **WHEN** the page enters reorder mode
- **THEN** the large clock is hidden for as long as reorder mode lasts

#### Scenario: Clear of the status bar
- **WHEN** the large clock is drawn
- **THEN** it does not overlap the status bar's 40 px

### Requirement: One clock at a time
The status bar draws its page name where its clock is, not beside it, so only one of the two is ever
on the screen. On a home page the large clock takes the top, so the status bar's clock SHALL be shown
on neither: at the top the large clock stands alone, and once the page is scrolled the status bar
shows the page name, as it does on any other page.

#### Scenario: At the top of a home page
- **WHEN** a home page is at the top of its content
- **THEN** the large clock is drawn and the status bar shows no clock and no page name

#### Scenario: Scrolled into the content
- **WHEN** the home page is scrolled down past the header
- **THEN** the status bar shows the page name, as on any other page, and no clock is drawn over it

#### Scenario: Scrolled back to the top
- **WHEN** the home page is scrolled back to the top
- **THEN** the page name goes and the large clock is shown again

#### Scenario: Swiped to an ordinary page
- **WHEN** the current page changes from a home page to one without the large clock
- **THEN** the status bar's clock is shown again at the top of that page

### Requirement: The home page's now-playing card
When the home page's activity bar has an item, the header SHALL grow and show that item as a card of
at most 180 px: a media player as `MediaComponent` draws it below 260 px — artwork on the left at a
third of the width, the title and its second line beside it — and anything else as its icon and name.
The 420 px artwork hero SHALL NOT be used on the home page. More than one item SHALL keep the page
indicator and the one-item snap the activity bar already has.

#### Scenario: Nothing playing
- **WHEN** the home page's activity bar has no item
- **THEN** the header is its unchanged height and the clock has the whole header

#### Scenario: One player playing
- **WHEN** one media player of the home page is playing
- **THEN** the header grows, the clock keeps its place and the card appears under it, and the tiles
  move down with the header

#### Scenario: Three players playing
- **WHEN** three media players of the home page are playing
- **THEN** one card is shown at a time, left and right move between them, and three dots under the
  card mark which one is shown

#### Scenario: The shown player stops
- **WHEN** the player whose card is shown stops playing and leaves the activity bar
- **THEN** the card that takes its place is a neighbour's, the dots lose one, and the header shrinks
  when the last one goes

#### Scenario: A player with no artwork
- **WHEN** the shown player has no artwork
- **THEN** the card keeps its height and shows the player's icon where the artwork would be

### Requirement: The room page
A group whose open mode is `page` SHALL, when it is opened, show a screen over the main screen: a
title bar with the group's name and a close control, and the group's entities as full-width entity
rows of 140 px, 10 px apart, in the group's order. The rows SHALL be the rows an open group tile
shows, with the same quick actions and the same long press to the entity screen. BACK and the close
control SHALL return to the page the group was opened from, with that group still the selected tile.

#### Scenario: Opening a room
- **WHEN** a group whose open mode is `page` is tapped
- **THEN** the room page opens over the main screen and the main page does not grow

#### Scenario: Walking the rows
- **WHEN** the room page is open and DPAD_DOWN is pressed past the last row
- **THEN** the selection stays on the last row; the room page does not wrap and does not leave itself

#### Scenario: A row's quick action
- **WHEN** DPAD_MIDDLE is pressed on a selected row
- **THEN** the row's quick action runs, as it does in an open group tile

#### Scenario: A row's entity screen
- **WHEN** a row is long-pressed, or DPAD_MIDDLE is held on it
- **THEN** that entity's screen opens over the room page, and BACK returns to the room page

#### Scenario: Leaving the room
- **WHEN** BACK is pressed on the room page
- **THEN** the main page is shown again with the group tile selected and the page unscrolled from
  where it was

#### Scenario: More rows than fit
- **WHEN** the group has more entities than the panel's height holds
- **THEN** the rows scroll, and the title bar stays

#### Scenario: The group is emptied while the room page is open
- **WHEN** the last entity is removed from the group by the core while its room page is open
- **THEN** the room page closes and the main page is shown with the group tile selected

#### Scenario: The group is deleted while the room page is open
- **WHEN** the group is deleted by the core while its room page is open
- **THEN** the room page closes, no error is shown, and the tile is gone from the page
