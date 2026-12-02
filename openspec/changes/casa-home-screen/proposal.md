# Casa home screen

## Why

The main page of a profile is a list of tiles with a 260 px header. It answers "what can I control"
well and "what is the house doing" not at all: the time is 22 px in the corner of the status bar, the
page's background image is decoration behind nothing, and a house with five rooms needs five pages,
each a horizontal swipe away from the others, each with its own name to remember.

A remote that lies on a table is picked up to do one of three things: change what the television is
doing, change how loud it is, or change a room. The first two are entities and already have tiles.
The third is a group, and a group tile today opens inside the list: the tile grows, pushes the rest of
the page down, and the room's entities are read through a hole in the middle of a list of other
things. On a 480 x 800 panel an open group of six entities is taller than the screen.

So the home screen should say the time, in the size a clock on a wall is read at, over the picture
that is already loaded behind the header; list the few things worth a top-level row; and give a room a
page of its own rather than a hole in this one. Nothing here needs the core to learn anything new: a
room is a group the core already serves with `get_groups`, and the picture is the page background the
header already draws.

## What Changes

- **A clock in the page header.** On a profile's first page the header draws the time large, centred,
  over the background image it already shows dimmed. The status bar's own small clock hides while the
  large one is visible and comes back when the page is scrolled, which is the swap the status bar
  already performs between the clock and the page name.
- **The header's compact now-playing card.** When a media player on the page is playing, the header
  grows and shows the player as `MediaComponent` already draws it below 260 px: artwork on the left at
  a third of the width, title and second line beside it. Several playing players stay one swipe apart
  with the page indicator the header already has. The 680 px header with the 420 px artwork hero is
  not used while the clock is on, because the clock has taken that height.
- **A group tile can open a page instead of opening in place.** A group gains an open mode, held by
  the UI on the remote and not by the core: `inline` is today's behaviour, `page` opens a room page.
  The room page is a title bar with the group's name and the group's entity rows full width, which is
  the open group tile with the page it was never given.
- **No new page kind, no new entity kind, no new Core-API message.** The home screen is a main page
  whose tiles are entities and groups; the room page is a screen over it, like an entity screen.

## Non-Goals

- Replacing the page selector or the horizontal page swipe. Left and right keep their meaning: pages
  when the list has the input, players when the header's card has it.
- A second clock anywhere else, a clock on an activity or remote page, or a clock face other than the
  time the status bar already formats (`Config.clock24h`).
- Weather, forecast or any datum the core does not already serve as an entity. The temperature beside
  the battery in the designs is a sensor entity's tile, not a new source.
- Changing what a group is. A group stays a named, ordered list of entities of one profile.
- A landscape that changes by itself, and casa's depth clock, where the skyline overlaps the digits.
  The header draws the page's background image and which image that is stays the user's choice. Both
  were spiked and both work; what they cost, and why a rotation is the wrong shape for a screen that
  is awake for seconds at a time, is design.md Q-2.

## Impact

- **Capabilities:** `casa-home` (new), `pages` (modified: the header's clock and its heights),
  `groups` (modified: the open mode and the room page).
- **Hardware:** both models. The clock, the card and the room page are laid out from the panel height,
  so 480 x 800 (Remote 3) and 480 x 854 (Remote Two) differ only in the room page's row count
  (ADR 0008).
- **Core version:** none. `get_groups`, the group events and the page items are the ones in use today;
  the open mode is stored on the remote, as the selection fill strength is (ADR 0021).
- **Fork:** this change is `casa` branch work on a fork of the Unfolded Circle UI. It adds no upstream
  dependency and removes nothing, so it can be offered upstream behind the setting that gates it.
