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

### Requirement: The home page's now-playing block
When the home page's activity bar has an item, the header SHALL grow and show that item as a block of
its own: the artwork at 104 px, the player's name above the title and whoever it is by, and a
progress row beneath all of it. The block SHALL NOT be a card - no container, no fill - and SHALL NOT
take the d-pad selection. More than one item SHALL keep the page indicator the activity bar has.

#### Scenario: Nothing playing
- **WHEN** the home page's activity bar has no item
- **THEN** the header is its unchanged height and the clock has the whole header

#### Scenario: One player playing
- **WHEN** one media player of the home page is playing
- **THEN** the header grows, the clock keeps its place and the block appears under it, and the tiles
  move down with the header

#### Scenario: A player with no artwork
- **WHEN** the shown player gives no artwork
- **THEN** the block keeps its height, shows the player's icon where the artwork would be, and still
  shows the title and the artist

#### Scenario: Stepping through the page
- **WHEN** the d-pad walks the page's tiles
- **THEN** the selection never lands on the block, because it belongs to the header

#### Scenario: Three players playing
- **WHEN** three media players of the home page are playing
- **THEN** one block is shown at a time, left and right move between them, and three dots under it
  mark which one is shown

#### Scenario: The shown player stops
- **WHEN** the player whose block is shown stops playing and leaves the activity bar
- **THEN** the block that takes its place is a neighbour's, the dots lose one, and the header shrinks
  when the last one goes

### Requirement: The progress row
The block SHALL show a progress row where the player reports a duration: the time elapsed at the
left, the time remaining at the right as a negative, both in the value type role, and a plain bar
beneath them spanning the whole block. The bar SHALL carry no grip, because this row does not seek.

#### Scenario: A player with no duration
- **WHEN** the player reports no duration
- **THEN** no progress row is drawn, because a bar that cannot move says the wrong thing

#### Scenario: Playing
- **WHEN** the player reports a position of 180 s in a duration of 240 s
- **THEN** the row reads "3:00" and "-1:00" and the bar is three quarters filled

### Requirement: Tapping the artwork
Tapping the block's artwork SHALL pause a playing player and play a paused one, with the play or
pause glyph fading in over the artwork, swelling and fading out again. Paused artwork SHALL sit back
a little. The rest of the block SHALL open the player's screen, as the activity bar does.

#### Scenario: Tapping the artwork while playing
- **WHEN** the artwork is tapped and the player is playing
- **THEN** the player pauses and the pause glyph plays over the artwork

#### Scenario: Tapping beside the artwork
- **WHEN** the block is tapped anywhere but the artwork
- **THEN** that player's screen opens

### Requirement: Tiles over a scene
An entity tile SHALL have no background of its own, so whatever is behind the page shows through it.
The selection fill is unaffected.

#### Scenario: A page with no scene
- **WHEN** a page has no background
- **THEN** the tiles look exactly as they did, because transparent over black is black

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

### Requirement: A scene behind the home page
A scene SHALL be two pictures of one frame: the photograph, and its foreground cut out with
transparency. The home page SHALL show one when a scene set is available and none otherwise. A scene
whose cut-out is missing SHALL NOT be offered, because half a scene is a clock with nothing in front
of it.

#### Scenario: No scene set
- **WHEN** no scene set is available
- **THEN** the home page falls back to the header every other page draws, with the page's name

#### Scenario: Which scene
- **WHEN** the display wakes
- **THEN** one scene is chosen for it; the remote is awake for seconds at a time, so a rotation would
  only ever show one scene per pickup

#### Scenario: A scene missing its cut-out
- **WHEN** a photograph has no matching cut-out
- **THEN** that scene is not offered at all

### Requirement: The clock stands in the scene
The digits SHALL be drawn over the photograph and under the cut-out, so the skyline overlaps them.
They SHALL be filled with a gradient and SHALL never be drawn dark, whatever the picture behind them.

#### Scenario: Filled from the photograph
- **WHEN** the digits are filled from the picture they stand in
- **THEN** they match their background exactly and disappear, which is why the fill is a gradient

#### Scenario: The skyline
- **WHEN** a scene is shown
- **THEN** the cut-out covers the lower part of the digits, and they stay readable

### Requirement: A pale sky gets a halo
Every scene SHALL carry the measured brightness of the band its clock stands in. At or above 0.42 the
clock SHALL be given a dark halo behind it. Below that it SHALL have none.

#### Scenario: A bright sky
- **WHEN** the scene's measured sky brightness is 0.42 or more
- **THEN** a soft dark halo is drawn behind the digits and the digits stay light

#### Scenario: A dark sky
- **WHEN** the scene's measured sky brightness is below 0.42
- **THEN** no halo is drawn

### Requirement: The scene fades into the page
The scene SHALL fade to black before the page's content begins, and the fade SHALL be drawn over the
cut-out as well as over the photograph.

#### Scenario: A scene whose cut-out fills the lower picture
- **WHEN** the cut-out covers most of the picture, as a cityscape does
- **THEN** it fades with everything else, because the fade is drawn after it

#### Scenario: Where the content begins
- **WHEN** the tiles or the now-playing block begin
- **THEN** what is behind them is black, not a picture

### Requirement: The clock rolls
When the time changes, only the characters that changed SHALL move: the one leaving lifts and fades,
the one arriving rises into its place after a short delay. Every digit SHALL keep the width of a "0"
so the time does not jiggle as it ticks.

#### Scenario: A minute passing
- **WHEN** 16:09 becomes 16:10
- **THEN** the two minute digits roll and the hour does not move

#### Scenario: An hour passing
- **WHEN** 16:59 becomes 17:00
- **THEN** every character that changed rolls together
