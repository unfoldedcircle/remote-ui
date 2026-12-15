# Design system

Rules for every on-device screen of remote-ui, written for the Remote 3 LCD and the Remote Two OLED
alike. Read this before adding or changing a screen; read [key-navigation.md](key-navigation.md) for
how the keys reach it.

Status: **v2, decisions accepted.** Decisions D-1 to D-7 were accepted on 2026-10-07. D-2, D-3 and
D-5 were amended by the designer's revision of the mockups on 2026-10-07 (section 10). The questions
in section 11 are still open. Values marked *today* are what the current sources produce and are kept
here so a reviewer can tell old from new while the migration runs.

Mockups: [design-system/mockups](design-system/mockups/README.md), the current and proposed screens and a
token and state sheet. Audit and rationale: [design-system/audit.md](design-system/audit.md).

## 1. Why

The palette in `src/ui/colors.cpp` was tuned for a true black. On the Remote 3 the black is a dark
grey, and two things stop working:

- the d-pad selection, drawn as a `colors.dark` (#161616) fill on black (1.16:1, invisible),
- secondary text in `colors.light` (#787878) Space Mono 24 px (4.8:1 on the OLED, about 3.6:1 on
  the LCD in a lit room).

The audit behind this document found seven selection renderings, six gutter widths, five key/value
row styles and four title bars. The rules below reduce them to one per role.

The mockups are drawn at 480 x 850 px, the desktop simulator default. The panels are 480 x 854 on
the Remote Two and 480 x 800 on the Remote 3 ([ADR 0008](adr/0008-remote-two-and-remote-3-with-feature-parity.md)),
so a screen that fills the mockup height has 50 px less on the Remote 3.

## 2. Principles

1. **One palette for both panels.** Every token is chosen against a raised black. No per-model
   palette.
2. **Text meets AA at its size, with margin.** Secondary text at least 8:1 on black, primary 13.6:1.
   Nothing below 22 px, and 22 px only for captions.
3. **Two selection styles, one per kind of screen.** In menu-like lists, such as tiles, popup
   menus, the menus of the profile page, Settings and About, and the picker lists, the selected tile
   or row gets a lighter fill. On setting screens with switches, sliders or fields the selected row
   or control gets a 3 px ring. Never both on one element, and never a fill dark enough to vanish on
   the LCD.
4. **Emphasis by token, never by opacity.** Opacity is for disabled controls (0.4), dim layers
   (0.85), an unavailable entity (section 7) and the scrim over a page background image, whose
   strength the user sets per page in the web configurator (0 to 0.8, default 0.4) only.
5. **Sans for reading, mono for data.** Poppins for titles, labels, prose, help and buttons. Space
   Mono only for values: versions, addresses, times, codes, units.

## 3. Colour tokens

| Token             | Value   | On black | Replaces (today)              | Use                                                        |
| ----------------- | ------- | -------- | ----------------------------- | ---------------------------------------------------------- |
| `bg`              | #000000 | -        | `black`                       | Page background, bottom sheets, content on a pressed fill  |
| `textPrimary`     | #D0D0D0 | 13.6:1   | `offwhite`                    | Labels, prose, values, icons; the pressed fill             |
| `textSecondary`   | #A0A0A0 | 8.0:1    | `light` #787878               | Help, captions, states, inactive icons                     |
| `textDisabled`    | #7A7A7A | 4.9:1    | `inactiveText` #606060        | Only inside disabled controls                              |
| `textOnButton`    | #FFFFFF | 6.9:1 on primary | offwhite label        | Primary and destructive button labels                      |
| `surface`         | #1E1E1E | 1.26:1   | `dark` #161616, `secondaryButton` | Cards, fields, secondary buttons                       |
| `surfaceRaised`   | #2C2C2C | 1.5:1    | `medium` #232323              | Popup cards over a dim, switch and slider tracks           |
| `surfaceSelected` | #595959 | 3.0:1    | new                           | The strongest selection fill; the fill behind the selected link of a license document and the selected alternate key of the on-screen keyboard. Decided for now, see Q-3 |
| `selectionFill`   | user setting | -   | new                           | Fill of the selected tile or row in menu-like lists (section 6). Never with a ring. One of five levels the user sets in Display & Brightness (section 6, "Fill strength") |
| `divider`         | #3A3A3A | 1.85:1   | `medium`                      | 2 px separators, secondary button outline, sheet edge      |
| `focusRing`       | #D0D0D0 | 13.6:1   | `highlight` #C8C8C8           | 3 px ring on the selected settings row or control, and on buttons |
| `buttonPrimary`   | #5A5A5A | -        | `primaryButton`               | Primary button fill                                        |
| `redPressed`      | #FF0D2A | -        | new                           | Pressed destructive button; white label at 3.9:1 (large text) |
| `red`, `green`, `orange`, `yellow` | unchanged | ≥ 6:1 | same                 | Status and destructive. `blue` is not for text             |
| `sliderGradientCool` | #D5F7FF | - | new                      | Cool end of the colour temperature and the target temperature gradients of a slider item (section 7) |
| `sliderGradientWarm` | #F3AA67 | - | new                      | Warm end of the colour temperature gradient of a slider item |
| `sliderGradientHeat` | #C33030 | - | new                      | Heat end of the target temperature gradient of a slider item |
| `sliderOnFill`    | #000000 | -        | new                           | Text and icons over a light slider fill                    |
| `sliderGrip`      | #595959 | -        | new                           | Grip on the cursor band of a slider item                   |

Rules:

- Only tokens in QML. No literal hex, no `Qt.lighter` / `Qt.darker`, no `colors.white` for text.
- The old names in the "Replaces" column read the same colour as their token and stay until no
  screen uses them; `inactiveText`, `primaryButton` and `secondaryButton` are gone.
- The palette is generated for the default black base colour. The only screen that changes the base
  colour, the Colors settings page, is not in the menu; a tinted palette is not part of the design
  system.
- Media-tinted fills (progress bars) are clamped to at least 4.5:1 against their track.

## 4. Type roles

| Role            | Face and size                       | Colour                       | Used for                                                    |
| --------------- | ----------------------------------- | ---------------------------- | ----------------------------------------------------------- |
| Title           | Poppins 28 Medium                   | `textPrimary`                | Title bar of pages, sheets, dialogs                         |
| Section heading | Poppins 26 Medium                   | `textPrimary`                | "Known networks", "Added", drawer titles                    |
| Label / body    | Poppins 30 Regular                  | `textPrimary`                | Menu rows, setting labels, tile names, list rows            |
| Popup menu row  | Poppins 28 Regular                  | `textPrimary`                | Rows of a popup menu, including its Close row               |
| Prose           | Poppins 26 Regular, line height 1.3 | `textPrimary`                | Release notes, legal, driver instructions, dialog text      |
| Help            | Poppins 26 Regular                  | `textSecondary`              | Description under a setting, states, subtitles, key of a key/value row |
| Caption         | Poppins 22 Regular                  | `textSecondary`              | Timestamps, badges, tab labels. Smallest size allowed       |
| Value           | Space Mono 26 Regular               | `textPrimary`                | Versions, IP and MAC addresses, times, units, PIN, URLs     |
| Button          | Poppins 26 Medium                   | `textOnButton` / `textPrimary` | All buttons                                               |
| Display         | Poppins 56 / 90 / 180 Light         | `textPrimary`                | Sensor values, entity states, volume; page names in the page selector (56) |

Rules:

- Use the role functions on `fonts`: `fonts.title()`, `heading()`, `label()`, `menuRow()`, `prose()`,
  `help()`, `caption()`, `value()`, `button()`, `display(size)`. Do not pass pixel sizes from QML. A
  role sets the face and size only: take the colour from the table, and give prose
  `lineHeight: fonts.proseLineHeight`.
- Light weight only at 56 px and above. No Thin. No `lineHeight` below 1.2.
- Nothing below 22 px, and 22 px never in a colour weaker than `textSecondary`.
- Sentence case for every label ("24-hour time", "Known networks"). Every string through `qsTr`.

## 5. Layout

- **Gutter 20 px** on every page, sheet and dialog. Content, dividers, fields and buttons align to
  it.
- **Selectable rows and tiles** span from 8 px to width-8 so the selection never touches the bezel;
  their content keeps the 20 px gutter (12 px inner padding).
- **Key/value rows:** the key left in the help role, the value right in the value role, on one line;
  a long value elides. A value that has to be read in full, such as a MAC or IP address, goes on its
  own line under the key when the two do not fit next to each other, in any language
  (`KeyValueRow`, `fullValue`). Values that are long by nature (a URL, a developer name) always go
  under the key (`stacked`). A key/value row is read, not selected: 8 px vertical padding, denser than
  the row heights below, so the About page fits its information and its first entry on the Remote 3.
- **Title bar 80 px:** 80 x 80 back or close target at the edge, title centred. One component for
  pages, sheets and dialogs; onboarding uses it without the back target. A title too long to centre
  between the targets starts after the target and elides; without a target it centres within the
  gutters. A screen whose end action is not Close (the page selector's edit mode) puts its own icon
  on the end target.
- **Row heights** 80 (one line), 110 (two lines), 130 (tiles). Setting sections with help text size
  to content with 14 px vertical padding. Reorder rows with a handle may be 150. The page selector's
  rows are 150 with the page name centred in the display role at 56 px, up to two lines.
- **Picker rows with a description** on a setting screen (`MenuRow` with `description`): the label, the
  value and the chevron on the first line, a line in the help role under it that says what the row does.
  The label wraps once instead of eliding, and the row sizes to content with 14 px vertical padding,
  like a setting section with help text. Every picker row of such a screen gets one.
- **Dividers** 2 px `divider`, inset 20, between sections and between rows that are not cards.
- **Radii** `ui.cornerRadiusSmall` (8) for rows, tiles, buttons, cards; `ui.cornerRadiusLarge` (22)
  for fields, sheets, popups. No literals.
- **Icons** in boxes of 60 (row), 80 (title bar, close), 100 (tile); the glyph is half the box.
  A row that opens another screen ends with a chevron. A row with a value shows the value at the
  end; a row with a switch shows the switch.
- **Hit targets** at least 60 x 60. Buttons 80 tall. A pair of buttons is two equal columns with a
  20 px gap inside the gutter.
- **Bottom sheets** are `bg` black with a 22 px top radius and a 2 px `divider` edge, over a 0.85
  black dim. The edge, not a fill, separates the sheet from the dimmed page. Popup cards over a dim
  are `surfaceRaised`.
- **Popup menus end with a Close row** styled like every other row of the menu: 60 px icon box,
  label left-aligned. Close is not a button.
- **Scrolling pages** show one scroll indicator (`surfaceRaised` track, `textSecondary` thumb).

## 6. Selection and state contract

Every selection is bound to `ui.keyNavigationActive`: invisible after a touch, visible from the
first key press. Two exceptions keep the fill after a touch, to mark the current choice: the page
selector's current page, and the current value of a picker list. With the keypad the fill follows
the selection again. There are two styles, and the kind of screen decides which one it uses:
menu-like lists, whose rows are chosen as a whole, take the fill; setting screens, whose rows hold
switches, sliders or fields, take the ring (ADR 0020).

| Style | Looks like | Used on |
| ----- | ---------- | ------- |
| **Fill** | `selectionFill` on the whole tile or row, no ring, no border | Menu-like lists: entity and group tiles on a page, popup menu rows (page menu and every other `PopupMenu`), page selector rows, profile switcher rows; the menus whose rows open a page with a chevron: the profile page, Settings and About; the picker lists (`PopupList`: language, country, timezone, Wi-Fi country and band, integration dropdowns), in settings and in onboarding |
| **Ring** | 3 px `focusRing` around the selected element, no fill | Setting screens and set-up steps with switches, sliders or fields: settings rows and controls (for example Localization and Display), dock and integration lists, onboarding steps; buttons everywhere |

The mapping is decided (section 11, Q-1). Which style a screen takes is the designer's choice: a
menu-like settings screen, such as Localization, may move to the fill, which changes this table and
not ADR 0020.

- **Where the ring goes.** On the element that OK activates. A row of a setting screen that opens a
  page or picks a value gets the ring around the whole row. A setting section with a switch, slider
  or field gets the ring on the control only; its label and help text are not marked.
- **Fill visibility.** `surfaceSelected` is #595959, the lightest grey that keeps `textPrimary`
  readable on it: 3.0:1 against black on the OLED and about 2.4:1 on the LCD estimate. The
  designer's revision used #333333 (1.66:1 and about 1.5:1). #595959 is decided for now (section 11,
  Q-3); the device checks may still adjust it, here and in `Colors` only.
- **Fill strength** (ADR 0021). The user sets the strength of `selectionFill` with a five-step slider
  in Display & Brightness, under which a preview row shows the chosen fill. The levels are no fill,
  #161616, #2D2D2D, #434343 and #595959 (`surfaceSelected`): equal grey steps from black. The default
  is #434343, the second highest level. The UI stores the level on the remote, not in the core. At
  the lowest level a fill-style selection is not drawn. Everything on the fill stays `textPrimary`;
  it keeps at least 4.5:1 on every level. The link of a license document and the alternate keys of
  the on-screen keyboard keep `surfaceSelected`, so they never lose their selection.
- **Held while reordering** (page tiles, group rows, page selector rows): the ring marks the held
  element and the fill marks the selection, so a held element shows both while it moves. This is
  the one exception to "never both" (decided 2026-10-07, Q-5 of the change).
- **Text on the fill.** Everything on a selected fill is drawn in `textPrimary` (4.5:1 on #595959),
  including text that is `textSecondary` at rest, such as a tile's state line: `textSecondary` would
  drop to 2.7:1.
- Entering a screen by key preselects the first actionable element (`initialFocusItem` or a
  selection reset). Entering by touch preselects nothing, except the current page or value of the
  two exceptions.
- The selected element stays inside the middle 70 % of the viewport. When the focus chain ends,
  the page scrolls by half its height.
- **Pressed** inverts the element: `textPrimary` fill, and every label, icon and chevron on it in
  `bg` black (13.6:1). A secondary button keeps its `divider` outline. A pressed destructive button
  is `redPressed` with its white label.
- **Disabled:** opacity 0.4 on the whole control, switches and fields included. The row stays
  selectable so the help text can say why it is off; OK does nothing.
- **Current value** (the chosen option in a list of choices) is a check mark at the end of the row
  in `textPrimary`. In a picker list its row also has the fill while the keypad is not active, so
  the current value is not missed; with the keypad the fill follows the selection and the current
  value keeps its check mark.
- Destructive confirmations start on Cancel. Cancel is the secondary button variant.
- Every tappable element is reachable by d-pad, or has a d-pad equivalent on the same screen.
  Hints say "Press OK to ..." or name the action; never "Tap".
  - Recorded equivalents: BACK for a close icon and for the Cancel of the PIN pad; the page menu
    (HOME long press) for the profile icon in the status bar, the page title and the pull-down
    menu.
  - Touch only by design: typing in text and search fields, as the keypad does not operate the
    on-screen keyboard; links inside the Regulatory, Terms & conditions and Warranty texts.
  - The links of the license documents are walked with DOWN and UP and opened with OK. The selected
    link is drawn on the `surfaceSelected` fill behind its text: a ring cannot follow a link
    through the lines of a text.
  - An empty list selects the only target it has (its "Add" sheet, "Join other", the filter
    button), never nothing.

## 7. Components

Use these; do not re-implement their look inline.

| Component                     | Replaces                                                                                     |
| ----------------------------- | -------------------------------------------------------------------------------------------- |
| `Components.Selectable`       | `RowHighlight` and every inline selection rectangle. Draws the fill or the ring style (section 6), chosen by the host |
| `Components.TitleBar`         | `Settings.TopNavigation`, the SettingsNew / WebConfig header, Setup wrappers, dialog title bars, the page selector and profile switcher headers |
| `Components.SettingRow`       | The copied label + control + help blocks on the settings pages                               |
| `Components.MenuRow`          | The delegates of Settings, SettingsNew, Profile, About, PopupMenu, including the Close row   |
| `Components.KeyValueRow`      | `AboutInfo` and the hand-rolled key/value rows in About, SoftwareUpdate, WifiInfo, the dock and integration info pages |
| `Components.Button` `variant` | `primary` / `secondary` / `destructive`; retires bare text actions and mini buttons          |
| `Components.FormDialog`       | The rename / password dialogs. Its spacing tightens while the on-screen keyboard is up, so the buttons stay above it |
| `Components.Sheet`            | PopupMenu, WifiInfo, WifiJoin, DropDownMenu, delete drawers, the entity filter               |
| `Components.Dim`              | The 0.85 black behind a sheet or popup                                                       |
| `Components.UiPageBackground` | The full-screen image of an activity or remote page under a `bg` scrim of the strength the user set; it moves with its page and stays in place between neighbouring pages that share it |
| `Components.Divider`          | The 2 px separators, inset 20                                                                |
| `Components.ScrollIndicator`  | `ScrollBar` and the "more below" arrows: the one indicator of a scrolling page or list      |
| `Components.Prose`            | The scrolling bodies of ReleaseNotes and AboutPage. LicensePage and the UserAction body keep their own containers and use the prose role |

### Forms saved with Save

The IP settings pages are the one settings form that is saved as a whole (ADR 0024); every other setting applies when
it changes.

- **Form buttons.** "Cancel" (secondary) and "Save" (primary) are a pair of buttons after the last field of the page,
  two equal columns inside the gutter, reached with DOWN and walked with LEFT / RIGHT. Save is disabled (0.4) while a
  field has an error or nothing changed; Cancel and BACK discard the changes.
- **Persistent field error.** A field checked at the field (`InputField.persistentError`) shows a 2 px `red` border and
  its message below it in the caption role and `red`, from the moment the user leaves the field (or saves) until the
  value is valid. The haptic error plays when the error appears, not on every check. The host leaves room for the
  message (`persistentErrorHeight`). The 2 s error of `showError()` stays for the other forms.
- **Numeric keypad.** A field for an IPv4 address (`Qt.ImhFormattedNumbersOnly`) gets the numeric layout of the
  on-screen keyboard: the digits, ".", backspace, "Next" and hide, with the field shown above the keys as for every
  field. A validator on the field refuses a fourth dot and a number above 255. "Next" (and OK) moves to the next field
  of the form (`InputField.nextField`). Above the keys a row of quick picks offers the values the form suggests for the
  field (common subnet masks, the usual gateway, "Use gateway" for an empty DNS server); a pick replaces the value. The
  pick labels use the caption role on the key. Typing stays touch only, as for every text field. The d-pad stops on
  the field itself (its frame shows the selection) and OK or a tap opens the keypad in the field overlay; when the
  overlay closes, the d-pad continues from the field.

### Slider items

The slider item of an activity page (`SliderWidget.qml`) comes in three styles: `default`, a thin track with the label
and value above it; `bar`, where the whole item is the track with label, value and icons inside; and `buttons`, a
minus and a plus button around the value. The slider design is not final: its values are set here, in `Colors` and in
the `ui` constants only, so a change is a one-place edit. The slider tokens are provisional.

| Token | Value | Use |
| ----- | ----- | --- |
| `ui.sliderTrackThin`, `ui.sliderTrackThinPressed` | 14, 28 | Thickness of the default track at rest and while pressed; it is a pill |
| `ui.sliderAnimationDuration` | 200 ms | The default track growing while pressed |
| `ui.sliderBarRadius` | 16 | Corner radius of a bar, and the inner padding of its contents |
| `ui.sliderCursorWidth` | 22 | The cursor band, with the radius `ui.cornerRadiusSmall` |
| `ui.sliderGripSize` | 4 x 24 | The grip on the cursor band, in `sliderGrip` |
| `ui.sliderTickSize` | 2 x 10 | Tick marks of a discrete default slider; its width is also the width of the separators of a discrete bar and of the zero line |
| `ui.sliderButtonSize` | 60 | The round minus and plus buttons |
| `ui.sliderIconSize` | 40 | The item's minimum and maximum icons and the button glyphs |
| `ui.disabledOpacity` | 0.4 | A slider item whose feature is not supported |

- **Track and fill.** The default track is `surfaceRaised`, a bar `surface`. The fill is `textPrimary` (colour
  `neutral`), the light's colour (`entity`) or the feature gradient (`gradient`), from the start, from zero (`center`,
  with a 2 px `textSecondary` zero line) or as a cursor band. A cursor on a gradient is `textPrimary` over the
  gradient track. Which colour and fill a feature takes without a setting is the table in `SliderStyle`
  (`src/ui/entity/sliderStyle.cpp`), not a rule of this document.
- **Text over the fill.** Label, value and icons inside a bar switch to `sliderOnFill` or `textPrimary` where they lie
  over the fill, whichever has the higher contrast on it.
- **Discrete.** A range of at most 10 positions shows a separator in `bg` between the positions of a bar and a tick
  mark in `textSecondary` at each position of a default slider.
- **Buttons** are `surfaceRaised` circles; pressed, they invert like every pressed element (section 6).
- **Number item buttons.** The minus and plus buttons of a number item (`NumberWidget.qml`) have no fill at rest, so
  a page background shows through as with the other buttons of a page; pressed, they invert (section 6).
- **Unavailable entity and unsupported feature** follow "No value and unavailable" below.

### Toggle items

The toggle item of an activity or remote page (`ToggleWidget.qml`) is `Components.Switch`, the switch of the settings
screens, with its check mark for every feature. The switch keeps its 90 x 60 and is only made smaller, in the same
proportions, when the item is. The label is one line in the help role, the item icon in `ui.sliderIconSize`; with
`label_position` `left` they are left aligned with the switch at the right edge, with `top` and on an item one cell
wide they are centred above it. The whole item is the tap target; there is no pressed look and no busy indicator. A
feature that is not supported is drawn at `ui.disabledOpacity`; an unavailable entity has the look below, with the
icon at `ui.unavailableOpacity` and the switch drawn off but not dimmed, since its dark track would vanish on black.
In both cases the red mark is in the top right corner and not dimmed.

### Color wheel items

The color wheel item of an activity page (`ColorWheelWidget.qml`) has one look: the hue and saturation wheel of the
light colour page, always at full brightness. Its colours are the light's, not design colours. The label is one line in
the help role and `textSecondary`, centred above the wheel or, with `label_position` `bottom`, below it, 6 px from the
square. The wheel takes the largest square beside the label, inset by half the knob; spare room stays empty. The knob
is filled with the light's colour and has a 4 px ring in `textPrimary`, `textDisabled` while the light is off; it is
36 px on a square narrower than 280 px and 48 px otherwise, and 12 px larger while dragged. An off light draws the
wheel at 35 %, an unknown colour draws no knob. A light without the `color` feature draws the wheel at
`ui.disabledOpacity`; an unavailable light has the look below, with the wheel at `ui.unavailableOpacity`. In both
cases there is no knob and the red mark is in the top right corner.

### No value and unavailable

One placeholder stands for every value that is not known: "—" (em dash, U+2014), without a unit. "N/A" and "--" are
not used. Poppins and Space Mono both have the glyph.

1. **No value** (never reported, null, unknown): the value reads "—".
2. **Unavailable entity**: the unavailable look below with the value "—". A detail screen covers its controls with
   the "Entity unavailable" overlay.
3. **Missing entity or unsupported feature** (a configuration error): the red mark and "—"; the log names the reason.
   An entity that is not loaded reads "—" without the mark as long as a failed load is not reported to the UI, since
   it cannot be told from one that is still loading.

| Token | Value | Use |
| ----- | ----- | --- |
| `ui.unavailableMarkSize` | 30 | The red link-slash mark (`uc:link-slash` in `red`): before the label of a select and number item, in the top right corner 10 px from the edges on every other page item |
| `ui.unavailableOpacity`, `ui.unavailableLabelOpacity` | 0.15, 0.5 | Track, value, icons and buttons, and the label, of an unavailable entity |

The sensor, select, slider, number, toggle and color wheel items use these tokens. The sensor, slider, toggle and color wheel items draw the mark in the top right corner, not dimmed, as the web configurator's page preview does; the select and number items keep it before the label. The text and icon command buttons, the media
item and the web view item of an activity page only show the mark, in the top right corner 10 px from the edges, as
the web configurator's page preview draws it (`UnavailableMark.qml`); their content is not dimmed. A command button is
marked by the entity of its command.

## 8. Checklist for a new screen

1. Title bar from `Components.TitleBar`, 20 px gutter, 2 px dividers.
2. Every text through a type role; no pixel sizes, nothing below 22 px, no opacity on text.
3. Every colour a token; no literals, no `Qt.lighter` / `Qt.darker`. `./design-check.sh` finds the
   breaches of items 2 and 3 that a script can see, and CI runs it.
4. Every selectable element drawn by `Components.Selectable` (or a component built on it), bound
   to `ui.keyNavigationActive`, in the style of the screen's kind (section 6).
5. Every tappable element reachable by key; `initialFocusItem` or selection reset on entry;
   `scrollTarget` set on a scrolling page.
6. Buttons through the three variants; Cancel preselected on destructive confirmations.
7. Long German and French strings checked: nothing pushed off screen, nothing elided that matters.
   Vertical fit checked at the Remote 3 height of 800 px.
8. Walked with the keypad on hardware (or `UC_MODEL=DEV` on the desktop, see
   [key-navigation.md](key-navigation.md) section 8) after opening by key and by touch; QML log free
   of binding loops and TypeErrors.
9. Then the key-navigation checklist in [key-navigation.md](key-navigation.md) section 9.

## 9. Implementation

The migration runs in the six phases of the [audit](design-system/audit.md#9-migration-plan): tokens, selection component, type roles,
structure, reachability, guardrails. Each phase starts as an OpenSpec change
([workflow](workflow.md)); the first change records the decisions in section 10 as ADRs, and later
changes reference them. This document stays the reference for how a screen looks.

## 10. Decisions

| ID  | Decision                                                           | Status |
| --- | ------------------------------------------------------------------ | ------ |
| D-1 | Help text and prose in Poppins; Space Mono stays the value face    | Accepted |
| D-2 | Selection style: fill in menu-like lists, ring on setting screens with switches, sliders or fields, never both | Accepted, amended by the designer, then for the profile, Settings and About menus and the picker lists. Proposed: ring plus fill everywhere |
| D-3 | In settings the ring marks the control, not the whole section      | Accepted, amended by the designer. Proposed: the whole section |
| D-4 | Title bar 80 px with Poppins 28 Medium                             | Accepted |
| D-5 | Home tiles black at rest; a selected tile gets the `surfaceSelected` fill, no ring | Accepted, amended by the designer. Proposed: ring plus fill. Fill value decided for now (Q-3) |
| D-6 | One palette for both panels                                        | Accepted |
| D-7 | Phase 4 covers settings, onboarding, docks and integrations first; entity detail screens later | Accepted |

The designer's revision also changed three rules without a decision ID. Popup menus close with a
Close row instead of a secondary button. The page menu sheet is black with a divider edge instead of
`surface`. Pressed elements invert instead of shifting the fill one step.

## 11. Open questions

| ID  | Question | Proposed answer |
| --- | -------- | --------------- |
| Q-1 | Which screens beyond the mockups use the fill style and which the ring style? | Decided 2026-10-12 by the maintainer, as implemented: the fill in menu-like lists, the ring on setting screens with switches, sliders or fields and on buttons (section 6). Moving a screen between the styles is the designer's choice and changes section 6 only |
| Q-2 | Focus ring colour: the revised screens use #D0D0D0, once at 92 % opacity; the token sheet still shows #C8C8C8 | Decided 2026-10-12 by the maintainer: opaque #D0D0D0, the same value as `textPrimary` |
| Q-3 | Is the provisional #595959 fill right on the devices? It replaces the designer's #333333 so the selection is easy to judge on a Remote 3 in a lit room | Decided 2026-10-12 by the maintainer: #595959 for now. The device checks may still adjust it, towards #333333 if it looks too heavy; the value is set in this document and `Colors` only, not in an ADR. Amended 2026-11-12 by the maintainer: users disagree on it, so #595959 is the strongest of five levels the user chooses from, and the default is the second highest (section 6, "Fill strength", ADR 0021) |
| Q-4 | Do all bottom sheets become black with a divider edge, or only popup menus on the main UI? | Decided 2026-10-07 by the designer: all bottom sheets, one rule: WifiInfo, WifiJoin, DropDownMenu and the delete drawers too |
| Q-8 | The mockups draw tile and list subtitles in Poppins 24 and the release-notes date in Space Mono 22; the type table has no such sizes | Decided 2026-10-12 by the maintainer, as implemented: subtitles and states use the help role (Poppins 26) on every screen, timestamps the caption role (Poppins 22); the release-notes date is part of the release notes text, in the prose role |
