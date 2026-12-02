## Context

The proposal says why. This change is written before the work: nothing of it is implemented. The
screens it describes were designed first, on a canvas traced from the shipped app, and this design
records what the code already provides, what has to be built, and what is still undecided.

The guiding constraint is ADR 0005: the UI talks to remote-core over the Core-API WebSocket and holds
no business logic. A "room" therefore cannot be a new idea of the UI's. It is a group — the core's own
named, ordered list of entities — shown differently. Every decision below is checked against that.

### Current State Analysis (`main` at `68477a4`)

- **A page is a `ListView` with a header.** `src/qml/components/Page.qml:23` is the page; `:33`
  gives it `header: header`, and the header (`:168`) is an `Item` of 260 px that holds the page's
  background image and, under it, the activity bar.
- **The header already has three heights.** `reCalculateHeaderHeight()` (Page.qml:189-211) sets
  `680 - (hasMediaComponent ? 0 : 240)` when `activityList.count > 0 && Config.enableActivityBar`,
  and 260 otherwise: 260, 440, 680. The height animates over 500 ms (`Behavior on height`,
  OutExpo), and while the page sits at its top and no finger is down, `pinToTop` keeps
  `page.contentY = page.originY` every frame so the tiles follow the header instead of sliding
  under it (`:213-230`). This is the mechanism the now-playing card needs, already written and
  already tested.
- **The background image is already a landscape.** `headerImage` (Page.qml:237-256) is
  `resource.getBackgroundImage(pageImage)`, clipped to the top 480 x 275 of a taller image and
  decoded at the header's scale, with a dimming gradient over its lower 40 % (`:258-270`). The
  change `ui-page-background` extends the accepted sizes to 480 x 800 and 480 x 854. So the picture
  the clock stands in front of exists, is the user's choice, and costs this change nothing.
- **The activity bar is already a swipeable carousel with dots.** `activityList` (Page.qml:323-342)
  is a horizontal `ListView` with `SnapOneItem` and `StrictlyEnforceRange` over the
  `pageActivities` model; the `PageIndicator` under it (`:705-728`) draws 10 x 10 dots of radius 5
  in `colors.offwhite` at opacity 0.6 for the ones not current, and is visible when
  `activityList.count > 1`. The designs drew 12 px dots; the shipped size is 10.
- **The compact now-playing card already exists.** `MediaComponent.qml:52` is
  `property bool isComponentHorizontal: mediaComponent.height < 260`, and in that mode the artwork
  takes `parent.width / 3` anchored left (`:105-110`) with the title and artist beside it
  (`:207-212`). The page header passes `isComponentHorizontal: false` and
  `mediaImage.shrinkHeight = true` (Page.qml:689-700) and gives it
  `mediaComponentHeight: hasMediaComponent ? 420 : 180` (`:368`). The card the designs show is this
  component at 180 px, which is what it draws by itself when nobody overrides the property.
- **The entity icon without artwork is 180 x 180.** `entityIcon` (Page.qml:670-688) is a
  `colors.dark` rectangle of radius 8 with a 90 px icon, shown when `hasMediaComponent` is false.
- **The model is computed in C++.** `PageItemList* pageActivities()` (`src/ui/page/page.h:92`),
  filled and emptied by `page.cpp:242-250`, exposed as the role `pageActivities`
  (`src/ui/page/pages.cpp:105`). The UI asks the core for nothing extra to know what is playing.
- **A clock exists, 22 px, in the corner.** `StatusBar.qml` is 40 px high; `timeText` (`:120-131`)
  is `Config.clock24h ? Qt.formatTime(ui.time,"hh:mm") : Qt.formatTime(ui.time,"hh:mm a")` in
  `fonts.statusbarClock`, 10 px from the left. The status bar already swaps it for the page name on
  scroll: at `contentY > -200` with a downward difference it sets `bg.opacity = 1`,
  `timeText.opacity = 0` and `pageNameOffset = 0`, and reverses that past -200 (`:36-70`). The
  opacity animates over 300 ms. So "one clock at a time" is a condition added to a swap that is
  written, not a new behaviour.
- **A group tile opens in place.** `openspec/specs/groups/spec.md`: a closed tile is 130 px with a
  chevron, the name, "<n> entities" and a switch; opening lists the entities as 140 px rows 10 px
  apart, animating over 300 ms. There is no room page and no way for a group to open anything.
  `src/qml/components/group/Base.qml` is the tile.
- **Selection is a component, and its colour is the user's.** `Selectable.qml` draws style `fill`
  as `colors.selectionFill` with `radius: ui.cornerRadiusSmall`, only while
  `ui.keyNavigationActive || shownAfterTouch`. ADR 0021 gives the user a five-step fill strength —
  no fill, #161616, #2D2D2D, #434343, #595959 — defaulting to #434343. The designs drew #595959
  square; the shipped fill is rounded and is the user's level, not ours.
- **The type scale has no clock size.** `docs/design-system.md:95` gives Display as
  Poppins 56 / 90 / 180 Light, and `:103-104` allow Light only at 56 and above and nothing below
  22. The designs drew the clock at 146 with -6 letter-spacing, which is not a step of the scale.

The short version: of the six pieces the home screen needs — the landscape, the growing header, the
carousel, the dots, the compact card, the entity rows — five are in the tree. What this change adds
is a clock, a room page, and the decision of which header height the home page may use.

## Decisions

### D1 — A room is a group, not a new concept
The room page shows a group. The UI fetches groups with `get_groups` as it does today, and sends
nothing new.

*Alternatives.* A new Core-API object for a room: a core change, a firmware dependency, and a second
idea that means what a group already means. A UI-local list of rooms: business logic in the UI,
against ADR 0005, and invisible to the web configurator, so the user would curate rooms twice.

### D2 — The open mode is a UI preference stored on the remote, keyed by group id
`inline` (today) or `page`, default `inline`, set in the group's edit menu, kept where the UI keeps
the fill strength.

*Alternatives.* A field on the group in the core: the right long-term home, but it needs a Core-API
change and a core release, and it is a display preference, which ADR 0021 has precedent for keeping
on the remote. A page-wide setting ("groups on this page open as pages"): fewer knobs, but a house
has a room group and an "all lights" group on the same page and they want opposite behaviour. See
Q-3 for what happens if the core later gains the field.

### D3 — The room page is the open group tile, promoted
The same 140 px entity rows, the same quick actions, the same long press to the entity screen, on a
screen over the main screen with a title bar. It is loaded the way an entity screen is loaded, so
BACK already works and the main page keeps its scroll position.

*Alternatives.* A new page in the page list per room: the user then swipes through rooms whether or
not they want to, the page selector fills with rooms, and every room needs creating twice. A
full-screen overlay with its own layout: a second way to draw an entity row, which drifts from the
first one.

### D4 — The clock goes in the page header, over the image, on the first page only
Drawn above the dimming gradient, centred in the header's upper part. "First page" means the
position, not the page: moving another page to the front moves the clock.

*Alternatives.* The clock in the status bar, enlarged: the status bar is 40 px and sits over every
screen, including activity and remote pages, where a 146 px clock has no room. A clock on every main
page: four pages of the same number, and the picture of each page then fights it.

### D5 — The home page never uses the 680 px header
With the clock on, the header is 260 or 440, and the card keeps `MediaComponent`'s own 180 px
horizontal form. The 420 px hero and the 680 px header stay for every other page.

*Alternatives.* Let the home page grow to 680: the clock is then off the screen whenever music plays,
which is exactly when the user is not looking at the clock — but also when they pick the remote up,
and the screen would change shape under their thumb. Shrink the clock when the card appears: two
clock sizes, and a 500 ms animation of a type size.

### D6 — The status bar's clock hides while the large one is visible
Not by a new rule but by the condition `large clock visible` added to the existing swap, so there is
one piece of code deciding which clock is shown.

*Alternatives.* Leave both: the same number twice, 20 px apart in the same colour. Remove the status
bar clock on the home page outright: it is then missing when the page is scrolled, which is when it
is the only clock there is.

### D7 — Left and right keep their meaning
The header's card takes left and right while it has the input, as the activity bar does today; the
list takes them for the page swipe. Rooms are rows, reached by up and down.

The first design put rooms on a horizontal rail and had left and right walk them. That was rejected
in review — rooms became rows and the room view became a page — and the rail would have been a third
meaning for left and right on one screen, against ADR 0007's one input idiom per screen.

### D8 — No new design tokens are invented here
The clock's size is an open question for the design system (Q-1), not a number chosen in QML. The
rows use the shipped `Selectable` fill at the user's strength and `ui.cornerRadiusSmall`, not the
square #595959 of the drawings.

### D9 - The fade is drawn after the cut-out, not on the photograph
The scene's fade to black is the last thing the header draws.

*Why it has to be.* The cut-out is painted over the whole picture; anything put on the photograph is
painted over and never seen. Six attempts went onto the photograph - inside the Image and outside it,
as a `LinearGradient` and as a `Rectangle`, once forced solid black end to end - and not one of them
changed a pixel. On a cityscape the cut-out IS most of the picture, which is exactly why it looked
like nothing was fading. The forced-black test is the one that settles it in a single build, and it
is the test to run first on anything that will not draw.

### D10 - The digits are filled with a gradient, never with the picture
*Alternative.* casa fills them from a frosted copy of the photograph, a third file per scene. At
480 px no part of the photograph is identifiable inside a digit, so the frosting is not what it
appears to be for - and filling them from the picture ITSELF makes them match their background and
vanish. What the fill has to do is differ from the picture behind it, which a gradient does for no
file at all.

### D11 - The clock is never dark; a pale sky gets a halo
*Alternative.* Switch the digits to dark over a bright sky, which is what casa's skyLum threshold
does for its chrome. Rejected on sight: a black clock on a photograph reads as a mistake. casa does
not do it either - its style sheet asks for "a soft dark halo, in place of the outline the digits
used to carry" - so the digits stay light and the contrast comes from behind them.

### D12 - Scene brightness is measured here, not copied from casa
`make-scenes.py` measures each cropped band and writes the numbers beside the pictures.

*Why not copy.* casa's skyLum is measured on the full 1920 x 1080 photograph; the crop changes the
picture. Measuring what is actually drawn costs nothing and reproduces casa's own published numbers
to a thousandth where they should agree (amsterdam 0.793 against 0.792, bluehour 0.201 against
0.200), which is also a check that the crop is doing what it claims.

### D13 - A room is a page, and every page is a room (supersedes D1, D3 and D4)
The scene, the clock and the now-playing block belong to any page, not to the profile's first one.

*What changed.* D1 answered "what is a room" with "a group", because a group is the core's own named,
ordered list of entities and inventing a second idea would have put business logic in the UI
(ADR 0005). That reasoning was sound and the answer was still wrong, because the core already has
the thing being described and it is not a group: a PAGE is named, belongs to a profile, holds
entities and groups, carries its own background image (the `ui-page-background` change), and is
already what the user swipes between. "A room the user can treat almost like the home screen" is a
page with the home treatment on it.

*What it costs.* Nothing in the UI's head, and nothing in the Core-API: a room is configured where a
page is configured, in the web configurator, for free. It also deletes work - `Pages::firstPageId`
existed only to answer "is this the first page", and went with the decision, along with its tests.

*What it leaves.* The group-opens-as-a-page work of phase 2 is not wasted but it is no longer what
"room" means: it is a group detail screen, which is a smaller and still useful thing. D2's open mode
stands on its own.

*Alternatives.* A room as a group with its own scene and settings: the UI would hold per-group
display state the core knows nothing about, and none of it would show in the web configurator. A
room as a new Core-API object: the cleanest on paper, but it needs a remote-core change and a
firmware release, so no fork can build it alone.

## Failure Mode Analysis

| # | What goes wrong | Why it can | What the design does |
| - | --------------- | ---------- | -------------------- |
| F1 | A 146 px clock over a bright part of the image is unreadable | The image is the user's, the dimming gradient covers only the lower 40 % of the header | The clock is drawn above the dimming, and Q-1 settles whether it needs its own scrim; the device check is on a bright image, not a dark one |
| F2 | The clock shows nothing at start-up | ADR 0015 draws the UI before it connects, and `ui.time` has no value until the system clock is read | No placeholder and no zeroes: the header is the image alone until the time arrives (`casa-home`, "No time yet") |
| F3 | The header animates between 260 and 440 repeatedly | A player that flickers between playing and paused rewrites `pageActivities` | Unchanged from today: the same 500 ms `Behavior` and the same model; this change adds no new trigger, and a flickering player already does this on every page |
| F4 | The card's player vanishes while it has the input | The core removes it from the activity bar when it stops | The carousel already re-snaps to a neighbour; the explicit scenario is in `casa-home` so the behaviour is pinned rather than inherited by accident |
| F5 | The room page outlives its group | The core deletes or empties the group while the page is open | The page closes and returns to the main page with the tile selected; no error (the groups spec already shows no error for a failed group load) |
| F6 | The room page is opened for an empty group | A group can have no entities | Tapping does not open, in either mode, and the chevron is dimmed — the existing empty-group rule, restated for the new mode |
| F7 | The kept open modes grow without bound | Groups are deleted over the life of the remote | The mode is discarded with the group; the store is keyed by group id and pruned when groups load |
| F8 | The selection is invisible on a room row | At fill strength level 0 no fill is drawn (ADR 0021) | Not this change's to fix: the room rows are the group rows, so they are exactly as visible as they are inside an open group today |
| F9 | The clock is drawn in reorder mode and is dragged | Reorder mode moves tiles under the header | The clock is hidden for the length of reorder mode, as the activity bar already is |
| F10 | The clock changes by an hour a second after start-up | `onClockTimerTimeOut` converts into the timezone the CORE sends, and the core's localization config arrives after the UI has drawn (ADR 0015). Until it does, the time is the machine's own zone; after it, the core's. Measured on the simulator: `cfgTz=''` gave 14:17 local, and 30 s later `cfgTz='UTC'` gave 13:18 | Accepted, not fixed. The core owns the timezone (ADR 0005) and the UI must follow it, so the jump is the UI becoming correct rather than becoming wrong. It is recorded because the status bar's 22 px clock made it invisible and a 150 px clock makes it the first thing on the screen. If it ever needs to go, the fix is to draw no clock until the core's localization config has arrived - the same rule as "No time yet", with a different trigger - and not to second-guess the core's zone |

## Resource Impact

- **No new library, no new linked dependency.** The clock is a `Text`, the room page a QML file in
  the existing qrc. ADR 0003's static binary is unaffected.
- **No new image.** The landscape is the page's background image, already decoded at the header's
  scale and already clipped to its top 480 x 275.
- **Memory.** One `Text` per page header, created once; one screen component loaded on demand and
  freed on BACK, as every entity screen is. The kept open modes are one small string per group.
- **The core.** No new message, no new subscription, no extra traffic. `get_groups` is sent when the
  profile loads, as today.
- **Start-up.** Nothing added before the first frame: the clock appears when the time does.

## Verification Target

1. **Unit tests** (ADR 0009) for the new logic: the header height chosen for the home page with and
   without a media image, the open mode store (default, set, kept, pruned with the group), and the
   "first page by position" rule when pages are reordered.
2. **Desktop simulator** against `uc-core-simulator` with two groups configured, one in each open
   mode, and two media players: the header at 260 and 440, the carousel and its dots with two
   players, the room page opened, walked, left with BACK, and emptied by the core while open.
3. **Device**, Remote 3 and Remote Two (ADR 0008): the clock over a bright and a dark background
   image, the 500 ms header animation with a finger on the panel, the room page's rows at both panel
   heights, and the keypad path through all of it with `ui.keyNavigationActive`.

## Open Questions

- **Q-1 — The clock's type. ANSWERED 2026-12-02: `display(150)`, hours and minutes only.** Measured in
  Poppins Light against the 440 px the gutter leaves on a 480 px panel: "00:00" is 397 px at 150,
  424 px at 160 and 477 px at 180; 180 px with -4 % tracking is 441 px, still over and crowding the
  colon. The decisive number is the meridiem: "00:00 am" is 416 px at 90 px and over the gutter from
  110 px on, so a clock that spells it can be no larger than about 95 px. One size cannot serve both
  formats, so the large clock shows hours and minutes only and the meridiem stays with the status
  bar's clock, which has it already. The design system gains a 150 px Display step
  (`docs/design-system.md` section 4); the drawings' 146 with -6 tracking is not a step and is not
  used.
- **Q-2 — One landscape or many. ANSWERED 2026-12-02 by a spike (branch `spike/casa-scene`,
  `abc00da`): a scene per wake rather than a rotation, and in two tiers, because the header is a
  harder problem than the pictures.** The question was asked as if the obstacle were the assets. It
  is not.

  *What casa has.* 24 scenes, three files each - the photo, a frosted copy the digits are filled with,
  and the foreground cut out and drawn over them - at 1920 x 1080, 15 MB in all, rotating every 60 s
  on the wall panels.

  *The crop is nearly free.* The header draws the top 480 x 275 of a background image. That band is
  1.745:1 and the photos are 1.778:1, so the crop keeps 1885 of 1920 px of width and the landscape
  survives; cropping the same photo to a 480 x 800 portrait would have kept a third of it. One scene
  comes to 135 KB in the band (18 + 12 + 106), so the whole set is about 3.2 MB.

  *The effect needs nothing new.* `Page.qml` already uses `OpacityMask` for the header's rounded
  corners, and the same effect fills the digits from the frosted copy. The skyline does overlap the
  time, as it does on the wall. Read the next paragraph before trusting anything else about the
  spike's first frames: for all of them the photo layer was not drawing at all.

  *A rotation is the wrong shape.* The remote's screen is off almost always and its own standby
  screen is already a clock; awake for seconds at a time, a 60 s rotation shows one scene per pickup.
  So the UI picks a scene when the display wakes and decodes one. No timer, and indistinguishable
  from a rotation in use.

  *Wired to the power mode.* A wake is a transition into `Normal` from any other mode - the display
  is dimmed in `Idle` and off in `Low_power` and `Suspend` (`system/power.h`) - so the page listens
  for `Power.powerModeChanged` and picks then. Normal to Normal is not a wake and must not change the
  picture under someone looking at it. UNEXERCISED: the UI only reads the power mode, the core owns
  it, and the simulated core never leaves the mode it starts in, so this path has never run. It needs
  a remote, or a core that changes mode.

  *The real obstacle is the header's three heights.* A composed scene has its ridge at one place in
  the frame, and `measure-scenes.py` sets casa's clock from exactly that place - which works because
  a wall panel has one viewport. Stretched to fill the header, the ridge lands clear below the digits
  at 440 px and buries more than half of them at 260 px; both were measured on the spike. The fix is
  to pin the scene to the 275 px band it was composed for and let the header grow underneath it,
  rather than scaling the picture with the header. **Verified**: measured per row by luminance at both
  header heights, the digits occupy the same device rows (102-166 and 104-162, the difference being
  glyph content) and the ridge meets them at the same rows (~156 and ~146). A composed scene survives
  the header changing height.

  *Two bugs in the spike, and what they cost.* The header image carries `visible: pageImage != ""`, so
  the photo layer draws only when the page has a background image from the core - and the simulator's
  page has none. Every early frame therefore showed the foreground cut-out alone, with the rows above
  the ridge measuring 0.1 of 255: not a dark sky, nothing at all. The scene's own sky IS darkish
  (`skyLum` 0.212), which is what made the bug easy to explain away, and it was explained away before
  it was measured. Separately, with no clip rect the source is decoded at the header's size and
  cropped to fill it, so a 480 x 275 picture in a 440 px header was scaled up 1.6x and lost its sides.
  The measurements above survive both, because the cut-out carries the ridge and the cut-out was the
  layer that drew; what does not survive is any judgement about how the thing looks, which was formed
  on a render with no sky in it. The lesson for the rest of this change: a header that draws no
  background image on a page that has none is correct stock behaviour, so a scene is not a background
  image with extra files - it needs its own reason to draw.

  *DECIDED 2026-12-02: the scenes are compiled in.* The question was where a scene set lives, and
  the answer the user gave was "so it works everywhere", which on a device means the binary: a
  static aarch64 build has no directory to read them from. 24 scenes at two files each are 4.5 MB,
  and the binary goes from 13.0 to 17.5 MB against the 100 MB the `platform-constraints` spec allows
  - so the budget that made this look expensive turns out to have room for it four times over. They
  live in `resources/scenes/` behind `resources/qrc/scenes.qrc`; `UC_SCENE_DIR` still points the UI
  at a directory instead, which is how a new set is tried without a rebuild. What remains is not a
  size question but a licensing one: whoever ships this has to be able to account for the
  photographs, and that is the fork owner's to answer, not the budget's.

  *Two tiers, and only the first is cheap.*
  - **A photo behind the clock** works today with no new code and nothing in the binary: it is the
    page's background image, uploaded in the web configurator, which the header already draws. What
    it cannot do is the depth: the core stores one image per page, so there is nowhere for the
    frosted copy and the cut-out to live.
  - **The depth clock** needs two files per scene travelling with the UI (see the frosted copy below),
    which means either about 3 MB of scenes in a static binary (ADR 0003), a handful of scenes rather
    than 24, or a new resource convention for a scene as a pair rather than an image. That is the
    decision this answer does not make, and it is a fork decision rather than an upstream one.

  *The frosted copy is not about being recognisable - CORRECTED 2026-12-02.* The first reading was
  that it earns nothing, because no part of the photograph is identifiable inside a digit at 480 px.
  That observation holds; the conclusion drawn from it did not, and building it showed the
  difference. Fill the digits from the photo itself and they match their background exactly and
  VANISH - the clock was simply gone on the first run with another scene. casa's frosted copy is
  blurred and lifted so the digits DIFFER from what is behind them, not so anyone can tell it is a
  photograph. What a scene needs is a fill that contrasts with its own picture, and a gradient does
  that for nothing. So: two files per scene, and the digits filled from a gradient rather than a
  third file.

  *The original observation, which still stands.* Checked on the device-sized render across two
  captures with different glyphs: no part of the photograph is identifiable inside a digit - no ridge,
  no rock, no horizon - and the fill reads as a pale blue-to-white diagonal gradient. casa's frosted
  file is made for a wall panel, where a digit is wide enough to hold recognisable picture; at 480 px
  a digit is about 80 px of stroke and there is nothing to recognise. So a scene on the Remote is two
  pictures, not three: the photo and the cut-out. That drops a stage from `make-scene.py`, and the
  digits take a gradient that is one line of QML - which is also what the drawings on the canvas
  already use. It saves little space, because the cut-out is 106 KB of the 135.

  *Two smaller things the spike turned up.* The stock header dims its background image to 30 % so
  tiles stay readable over it; a scene behind a clock needs about 25 % dim to read as a photograph at
  all, so the dim becomes a property of the page rather than a constant. And casa ships the cut-out
  as `.webp`, which this Qt build has no image plugin for - it was converted to PNG for the spike, and
  the foreground is then by far the largest of the three files.
- **Q-3 — Where the open mode lives if the core learns about it.** If remote-core later gives a group
  a display field, the remote's kept modes become a migration. Decide then whether the core's value
  wins, whether the remote's is uploaded once, or whether the two coexist; this change deliberately
  does not reserve a name in the Core-API for it.
