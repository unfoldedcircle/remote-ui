# Key navigation (d-pad / physical buttons)

How a physical button press reaches the UI, how a screen decides what to do with it, and the
traps that have bitten this code base more than once. Read this before touching anything that
reacts to `DPAD_*`, `BACK` or `HOME`, or before adding a screen that should be usable without the
touch screen.

Related: `src/ui/inputController.{h,cpp}`, `src/qml/components/ButtonNavigation.qml`,
`src/qml/settings/Page.qml`, `src/qml/onboarding/Page.qml`, `src/qml/components/help-overlay/`.

## 1. The two paths of every key press

Every key event that arrives at the application window travels **two independent paths**, and
neither path can stop the other:

1. **Input controller path.** `InputController::eventFilter` is installed on the window. It never
   consumes the event. It maps the Qt key to a button name (`DPAD_UP`, `DPAD_MIDDLE`, `BACK`,
   `VOLUME_UP`, … see `InputController::Buttons`) and emits `keyPressedFor(owner, key)` /
   `keyReleasedFor(owner, key)`. `owner` is the QML item that currently *owns the input* (section 2).
   Every `Components.ButtonNavigation` instance listens to these signals and runs the handlers of
   its `defaultConfig` / `overrideConfig` when the owner is its scope.
2. **QML focus chain.** The very same event then goes to the window's `activeFocusItem` and bubbles
   up its parent chain: `Keys.on*` handlers, `KeyNavigation.up/down/left/right`, `ListView`
   arrow handling, `Slider` left/right, `TextInput` accepting `Return`. `event.accepted = true`
   stops *this* path only.

   Order inside path 2, per item (Qt 5.15.2, `qquickitem.cpp`): `Keys.on*Pressed` handlers first,
   then the item's own C++ key handling (`ListView` arrows, `Slider`, `TextInput`), then
   `KeyNavigation` — it is an *AfterItem* filter in 5.15, whatever the documentation says. So a
   `Keys.onDownPressed` that accepts the event wins over `KeyNavigation.down`, and an item that
   ignores a key hands it to its `KeyNavigation` link *immediately*: a `ListView` with
   `interactive: false` (its built-in arrow handling is gated on `interactive` unless
   `keyNavigationEnabled` is set explicitly) is simply stepped over by the chain. A key nobody
   accepted bubbles up to the page root.

Consequences:

- A page must commit to **one idiom** for a given key. If a `ButtonNavigation` handler for
  `DPAD_DOWN` and a `KeyNavigation.down` chain both exist on the same screen, one press does both.
- `DPAD_MIDDLE` is `Qt::Key_Return`. `Components.Button` and `Components.Switch` handle
  `Keys.onReturnPressed` (path 2) and activate themselves when they hold the focus. A
  `DPAD_MIDDLE` handler in a `ButtonNavigation` (path 1) on a screen whose focused control is such
  a button fires *twice*: once as the handler, once as the button.
- A `TextField` that has the focus consumes `Return` through `onAccepted` (path 2). Do not add a
  `DPAD_MIDDLE` handler for the same form on path 1 (double submit).

### The order matters

Path 1 runs **before** path 2 for the same event. Anything a path-1 handler does synchronously is
already in effect when path 2 delivers the key to the focus chain. This is how the onboarding
"OK on the Hello screen agreed to the terms" bug happened: the path-1 handler moved to the next
step, that step took the input and focused its *Agree* button synchronously, and path 2 then
delivered `Return` to the freshly focused *Agree*.

Rule: **anything that changes the screen and moves the focus in reaction to a key press must be
deferred** (`Qt.callLater`) so the key press that triggered it is fully delivered first. The
onboarding page base does exactly that.

## 2. Input ownership: `takeControl()` / `releaseControl()`

`InputController` keeps a stack of QML items. The top of the stack (or `m_baseOwner` when the
stack is empty) is the `activeItem`, i.e. the owner passed along with every key (path 1).

- `ButtonNavigation.takeControl()` pushes its `scope` (its parent item by default) on top,
  `releaseControl()` removes it (the specific scope, not "the top").
- `setBaseOwner()` is called once by `MainContainer` for the main screen.
- The stack is cleaned on every change: items that are destroyed, hidden, disabled, or have a
  hidden/disabled ancestor (`isActuallyVisible`) are dropped. An item that takes the input while
  it is still hidden is dropped at the next stack change.
- `handlesOwner()` in `ButtonNavigation` accepts a key only when `owner === scope`, **or** when
  `overrideActive` is true — then the handler fires for *any* owner. Avoid `overrideActive` for
  anything a popup can cover; it exists for the main screen entity controls and a few sheets.
- Ownership is announced through `activeItemChanged` **after** the internal mutex is released
  (`notifyActiveChanged`). Handlers of that signal may call `takeControl()` again. Before this
  change a handler doing that deadlocked the UI thread (black screen after onboarding, hard reboot).
  Keep it that way: never emit from `InputController` while `m_mutex` is held.
- Do not take the input from inside `activeItemChanged` synchronously anyway; defer it
  (`Qt.callLater`) so the controller is not re-entered — see `help-overlay/Base.qml`.

Every popup/sheet/overlay that should react to keys takes the input when it opens and releases it
when it closes (`onOpened` / `onClosed`, or the end of its state transition). Use
`extendDefaultConfig({...})` to add keys to an existing `ButtonNavigation`, **never** assign
`defaultConfig: {...}` on an instance that already declares one (it replaces the whole object and
silently drops `BACK`/`HOME`, leaving the screen impossible to leave with the keypad).

The order of `takeControl()` calls is the order of the stack. Nested asynchronous loaders can
complete their *children* before the parent's `Component.onCompleted` runs (the help overlay inside
`MainContainer`/`NoPage`), so the parent's `takeControl()` may land on top of a child that should
be in front. The help overlay watches `activeItemChanged` and re-takes the input (deferred) when its
host container ends up in front while it is open.

## 3. Focus ownership: `manageFocus`

`takeControl()` only redirects path 1. It does **not** move the keyboard focus, so a page keeps
its focus and keeps reacting through path 2 while a popup owns the input on top of it.

`ButtonNavigation` has an opt-in `manageFocus` that ties the focus to the input ownership:

- When the scope becomes the input owner it *claims* the focus: `lastFocusItem` (the control the
  user was on) if it is still visible, else `initialFocusItem`, else the scope item itself.
- When another layer takes the input the focus is *parked* on the inert `ButtonNavigation` item,
  so the keys that still reach the scope through path 2 do nothing.
- Exception: if the layer that took the input lives **inside** the scope (a popup or form declared
  in the page) and has already focused its own control, that focus is left alone.
- The scope item itself never counts as "a selected control": a `SwipeView` hands the focus to
  its page wrapper after a level change, and that must not suppress the claim of the initial
  control.
- The claim from the focus-change handler is deferred (`Qt.callLater`): moving the focus from
  inside `onWindowFocusItemChanged` is a binding loop on `windowFocusItem`, which QML aborts, and
  the claim then silently never happens.
- The claim when the scope *regains* the input is deferred as well: the input usually comes back
  on the key press that closed the layer above (OK on Cancel in a drawer, BACK on a dialog), and
  that key is still travelling on path 2 — a control focused synchronously would act on it too (the
  dock delete drawer reopened itself through its opener row this way). A control that is still
  fading in when the claim runs is claimed again once it is visible (`reclaimFocus`).
- A dialog declared inside the page (`docks/Rename`, `PageAdd`, …) takes the input **deferred**
  and focuses its field **after** that, in the same deferred step. Its root is `enabled` by state,
  not by the finished fade-in: the input controller drops a disabled owner right away, and a
  disabled item refuses the focus. Focusing the field before the input is taken makes the page
  record the field as its `lastFocusItem` and it can not return to its own control afterwards.
- A drawer whose opener row lives inside it (the delete drawers of the detail popups) parks the
  page's focus itself when it opens: the "layer inside the scope keeps its own control" exception
  would otherwise leave the focus on the opener row.
- A page hand-over that runs while another layer still owns the input must stay *pending*, not
  bail: the dock setup's network popups report their result before they close, so the swipe view
  has already changed page when the popup releases the input. `docks/Configure.focusPage()` keeps
  the hand-over pending and applies it from `onHasInputControlChanged`; dropping it left
  `lastFocusItem` on the hidden WiFi page, the claim on regaining the input went there, and the
  next OK reopened the popup from behind.

`Settings.Page` and `Onboarding.Page` set `manageFocus: true`. A popup only needs it when it
navigates by focus itself (`WifiInfo`, `WifiJoin`).

`scrollTarget` (on `ButtonNavigation`, aliased by both page bases): point it at the page's
`Flickable` and the focused control is scrolled into view. A `Flickable` does not follow the
keyboard focus by itself; a `ListView` scrolls to its `currentIndex` on its own.

- `ensureVisible(item)` reveals the control's *section* — the direct child of the top-level layout
  inside the Flickable, i.e. a settings row with its title and description, a slider with its
  title — as long as that section fits into the viewport, and only the control itself otherwise (a
  `ListView` delegate, a drawer). Keep that structure (`Flickable > ColumnLayout > section`) for a
  page whose rows carry a description, or the description stays cut off (`1847c5f9`).
- `scrollBy(delta)` scrolls the target by `delta` pixels, clamped, and reports whether it moved.
  `Settings.Page` (and the dock/integration detail popups) use it from `Keys.onDownPressed` /
  `Keys.onUpPressed` on the page root: a key that reaches the root was accepted by no control and
  no `KeyNavigation` link, so the focus is at an end of the chain and the page scrolls on to the
  content after the last control. That handler is path 2 only, and it skips when the focus is on
  the page itself (an idiom-b page with a `scrollTarget`, `About.qml`, scrolls on path 1).
- `lastFocusItem` is an `Item` property and is nulled when the focused item is destroyed — a
  `ListView` delegate rebuilt by a model reset while a popup owns the input. A container that
  declares `property bool keypadFocusAnchor: true` (`WifiNetworkList`) is remembered as
  `lastFocusAnchor` and the scope comes back to it instead of its first control.

## 4. The three idioms for a screen

### a) Focus chain (settings pages, onboarding Terms/Finish/PIN-less forms)

Controls carry `KeyNavigation.up/down/left/right`, `Components.Button`/`Switch` react to `Return`
themselves, `highlight: activeFocus && ui.keyNavigationActive`. Set `initialFocusItem` on the page
and `scrollTarget` for a scrolling page. A tappable row (`Components.HapticMouseArea`) joins the
chain with `keypadActivatable: true` (Return runs its `clicked` handler) plus a
`Components.Selectable { selected: <row>.activeFocus }` ring (section 5).

A `ListView` in the chain (`WifiNetworkList`) must move its own selection: `keyNavigationEnabled:
false` (the built-in handling is gated on `interactive`, and it would move a second time where it
is on), `Keys.onDownPressed` / `Keys.onUpPressed` moving `currentIndex` and accepting the event,
`event.accepted = false` at either end so `KeyNavigation` continues, `Keys.onReturnPressed`
activating the current entry. The list calls `selectFirst()` / `selectLast()` on the neighbour it
hands the focus to, so entering a list from below lands on its last entry. The ListView gives the
keyboard focus to its current delegate; that delegate is destroyed when the model is replaced, so
the list remembers the selected entry by identifier (`restoreSelection()`) and is a
`keypadFocusAnchor` (section 3). The C++ side must not replace the model on every update
(`Wifi::updateNetworkList()` updates the network objects in place and emits `networkListChanged`
once, only when a network appeared or disappeared) — a list whose model is rebuilt on every
refresh cannot hold a focus and belongs to idiom b.

Forms with a focused `TextField` (rename dialogs, `ProfileAdd`, `WifiPassword`): `DPAD_MIDDLE` is
the field's Return and submits through `onAccepted` — never add a `DPAD_MIDDLE` handler to the
form's `ButtonNavigation` (double submit). Reach Cancel / OK with `inputField.KeyNavigation.down`.

An item that takes the d-pad keys itself ends the chain: the `WebView` of the web view test page
(`settings/settings/WebViewTest.qml`, `docs/webview.md`) forwards every arrow and OK to the web page
and accepts them, so the d-pad leaves it only through a tap on another control or BACK, which
closes the page. A key the test page needs while the d-pad is in there goes through path 1: the page
extends its `ButtonNavigation` with PREV / NEXT for the web view's history (`goBack()` /
`goForward()`, ignored without history), VOLUME + / - for its zoom (`zoomIn()` / `zoomOut()`)
and CHANNEL + / - to scroll it a page (`pageUp()` / `pageDown()`). That works because the item leaves the remote's buttons
unaccepted and unforwarded (`xkbKeysymForKey()` returns 0 for every Qt special key outside its
table, `webviewinput.cpp`), so on path 2 they bubble up to the page root unhandled. Two details
of such a path-1 handler on a page with a text field: it checks `keyboard.active` and does
nothing while the user types (the field's `moveInput: false` keeps the input with the page, so
the keyboard does not take it; `MediaBrowser.qml` does the same for its list keys), and it
declares an empty `pressed_repeat` when a held button must not repeat the action (without one,
`ButtonNavigation` runs `pressed` again for every auto-repeat press).

The fullscreen web view of a web view entity is the other way round: every button goes through
path 1, its button mapping ("Buttons of the fullscreen web view" in `docs/webview.md`), which sends
the d-pad and OK to the page by name (`WebViewItem::sendKey()`, with the keycodes of a keyboard),
tries a failed load again with OK, and passes buttons on to the activity's mapping. On path 2 the
`Keys` of its `WebView` (`WebViewPage.qml`) accept the remote's d-pad and OK, so the page gets each
press once. Only while the on-screen keyboard is up the mapping leaves the d-pad and OK alone, and
path 2 forwards them to the page's text field, like the keyboard's own key events (which also pass
the input controller: its Return is DPAD_MIDDLE). Both paths decide at the press, so a press, its
repeats and its release take one path. Its screen replaces BaseDetail's BACK default with one
without a long press (`extendDefaultConfig()`): a long press in the default makes `ButtonNavigation`
run a mapped BACK at its release, and a held one would run the default's long press.

### b) Button navigation driven selection (settings Docks/Integrations, onboarding WiFi/Dock/Integration)

The page's `ButtonNavigation` handles `DPAD_UP/DOWN/MIDDLE` and keeps the selection in page state:
`currentIndex` of the list plus a flag for the button below it. Highlights are explicit
(`highlight: page.skipSelected && ui.keyNavigationActive`, a `Components.Selectable` in the
delegate with `selected: ListView.isCurrentItem && list.keypadSelected`). No control has the
keyboard focus, so path 2 is inert. `docks/Discovery.qml` and `integrations/Discovery.qml` expose
`moveSelection()` / `selectLast()` / `activateSelection()` / `keypadSelected` for this;
`WifiNetworkList.qml` offers `keypadSelected` / `otherSelected` / `selectCurrent()` /
`activateOther()` and is walked by the onboarding wifi step through `currentIndex`.
`Components.BottomSheet` forwards `DPAD_UP/DOWN/MIDDLE` to an open item with that API, which is how
the settings Docks / Integrations pages drive the discovery inside their "Add" sheets.

`entities/EntityList.qml` is an idiom-b component: the host extends its own `ButtonNavigation` with
`keypadConfig()` and sets `keypadSelected`; the selection walks the filter button, the rows and the
two footer buttons (`zone`), LEFT/RIGHT move between the footer buttons and are otherwise free for
the host (tabs in `ManageEntities`). `group/GroupEdit.qml` walks header / rows / Done the same way and
adds a held row for reordering (`heldIndex`); a `long_press` on `DPAD_MIDDLE` is the key equivalent
of swipe-to-delete. The page menu (`HOME` long press, `MainContainer.openPageEditMenu()`) carries the
edit menu of the selected tile — the tile's own long press is taken by open / toggle. It is also the
keypad's way to everything the main screen opens by touch only: the page selector (page title) and
the profile page (status bar profile icon, pull-down menu), which leads on to the profile list, the
web configurator and the settings. A restricted profile gets a short menu with those two and the
tips. `NoPage.qml` has no page to carry the menu: it takes the input itself (base owner), OK adds the
first page and a `HOME` long press opens the same profile entry.
The home page adds no key. The large clock in the header of the profile's first page is drawn and
nothing else: it takes no input, so left and right keep the one meaning they have on every main
screen - the page swipe while the tiles have the input, and the player carousel while the header's
activity bar has it (ADR 0007, `casa-home-screen` D7). The clock sits where that page's name is
drawn, so it also costs no selectable element: the page keeps its name in the status bar on scroll
and in the page selector.

`Page.qml` clamps its `currentIndex` on every count and index change: saving the page after a
reorder rewrites the item list and a removed tile shrinks it, and both left the index past the end
with every main-container key handler throwing on the missing current tile. A touch user taps a
tile and recovers; a keypad user had no way back until a page change.

`group/RoomPage.qml` is a group opened as a page of its own. It has one idiom and no second path:
`DPAD_UP` and `DPAD_DOWN` walk its rows and stop at the ends, so the page neither wraps nor leaves
itself by key; `DPAD_MIDDLE` runs the selected row's quick action and a long press opens that
entity's screen, exactly as inside an open group tile; `BACK` closes it. It is reachable only by
touch on a group whose open mode is `page`, and it takes the input with `takeControl()` when its
opening transition finishes, in the same way `PageSelector` does. A touch user has two more ways out
than the keypad needs - the close control, and pulling the list down past its top - because a screen
that covers the main one should not depend on a button to leave.

`PageSelector.qml` and the page's reorder mode (`Page.qml` + `MainContainer.qml`) follow the same
held-row pattern: a long press on `DPAD_MIDDLE` picks a page up in the selector (and enters its edit
mode first), `DPAD_MIDDLE` picks a tile up in the reorder mode; `BACK` peels one layer at a time
(drop, hide the delete, leave the edit mode, close). `ProfileSwitch.qml` walks the profiles into the
"+" footer, its long press opens the profile menu. `Profile.qml` walks its header rows above the
menu with `headerSelection`. `IconSelector.qml` walks its grids by cell through the button navigation
(`keyNavigationEnabled: false`, no focus) with the tabs above and Close below.

A drawer or confirmation with a destructive action (`docks/Info.qml`, `integrations/Info.qml`)
starts its selection on *Cancel*; `DPAD_LEFT/RIGHT` move it. Bind its handlers to `pressed`, not
`released`: the drawer opens on the press of `DPAD_MIDDLE` on the row above it, and a `released`
handler would fire on the release of that same key.

Multi-step forms (`integrations/Configure.qml`, `docks/Configure.qml`, `group/GroupAdd.qml`): every
`SwipeView` step owns the input while it is the current step (`SwipeView.isCurrentItem`, taken and
released **deferred**), the hosting popup keeps a fallback `ButtonNavigation` and calls the setup's
`activateCurrentStep()` from `onOpened` (a step taking the input while the popup is still invisible
is dropped). A page change leaves the focus on the previous, still visible page — move it explicitly
(`focusPage()`). Dynamically created fields (`integrations/Settings.qml`) declare `focusItem` /
`navUp` / `navDown` (`fields/FieldBase.qml`) and bind their own `KeyNavigation` to them; the form
chains them after creation and points the last one at its Next button. `Components.InputField` takes
`navUp` / `navDown` / `navLeft` / `navRight` / `keyboardFollowsFocus` for the same reason: an attached
property can only be set on the item that declares it. Left and right move the caret first; the field
hands them on only at the start / end of its text. `Button`, `Switch` and `Checkbox` hide the
on-screen keyboard when they gain the focus.
Never reset the swipe view to its first step while the hosting popup is closing (Done / Try
again): the hosts unload the setup at the end of the popup's fade-out, and a step re-activated
behind the fading popup claims its text field and leaves the on-screen keyboard open over the page
below. A reset is only right where the popup stays open (`integrations/Setup.qml` on Try again).
`WifiSetup.qml` is a three-step popup of focus chains with the same deferred hand-over on a step change
(`focusStep()`), owning the input itself. Its security options are `Repeater` delegates: a delegate's
`KeyNavigation.down` can only point at the next option once that delegate exists, so the bindings read
`optionsVersion`, a counter of created delegates, to re-evaluate. OK on an option sets it checked
instead of toggling it, which would clear the exclusive group. `WifiPassword.qml` is the single-field
variant (field -> Cancel / Join).

### c) Grid selection (PIN keypad)

`Keypad.KeyPad` keeps `selectedIndex`; the page maps `DPAD_*` to `moveSelection(dx, dy)` and
`activateSelection()` through `extendDefaultConfig`. Both `settings/settings/AdminPin.qml` and
`onboarding/Pin.qml` do the same.

Never mix a and b on one screen for the same keys (section 1).

## 5. Rendering the selection: `ui.keyNavigationActive`

`ui.keyNavigationEnabled` is a constant per hardware model. `ui.keyNavigationActive` is
`keyNavigationEnabled && InputController.keypadActive`, where `keypadActive` becomes true on the
first physical key press and false on the next touch (mouse press / touch begin on the window).
**Every** selection highlight binds to `ui.keyNavigationActive`, so:

- a screen opened by touch shows no selection (no preselected button, no selected PIN digit),
- the selection appears with the first d-pad press and disappears again with the next touch.

Two exceptions keep the fill after a touch, to mark the current choice (`shownAfterTouch: true` on
their `Selectable`): the page selector's current page, and the current value of a picker list
(`PopupList`), whose fill follows the selection again once the keypad is active.

Use it for any new highlight; do not use `ui.keyNavigationEnabled` for rendering.

Draw the selection with `Components.Selectable`, not with a rectangle of your own. It fills its
parent, gates itself on `ui.keyNavigationActive` and exposes `shown` for the host's text colours.
Declare it as the first child of the selected element, so the content is drawn on top of it:

```qml
Components.Selectable {
    selected: row.ListView.isCurrentItem   // or activeFocus in a focus chain
    style: "fill"                          // main UI; the default "ring" for settings and set-up flows
}
```

The style follows the kind of screen (`docs/design-system.md` section 6, ADR 0020):

- **Fill** (`selectionFill`, whose strength the user sets) on the main UI: entity and group tiles,
  popup menu rows, page selector and profile switcher rows, the activity menu; in settings the menus
  of the profile page, Settings and About (`MenuRow` with `selectionStyle: "fill"`); the picker lists
  (`PopupList`) in settings and onboarding. Everything on the fill is drawn in `textPrimary`; bind
  secondary text to `selection.shown ? colors.textPrimary : …`.
- **Ring** (3 px `focusRing`) in settings and set-up flows and on buttons everywhere: around a row
  that OK activates as a whole, on the control of a setting with a switch, slider or field. The
  shared controls (`Button`, `Switch`, `Checkbox`, `Slider`, `InputField`, `SearchField`, the
  integration `Dropdown`) draw it themselves.

Never draw both on one element. A host sized from `childrenRect` cannot hold a `Selectable` (it
fills the parent, which then grows with it, a binding loop); the discovery cards set their border
to the same width and `focusRing` colour instead.

## 6. Onboarding specifics (`src/qml/onboarding/`)

- Every step derives from `Onboarding.Page`. It takes the input when it becomes the
  `SwipeView` current item (deferred, section 1) and releases it when it leaves; it emits
  `stepEntered()` / `stepLeft()` for the step's own work. **Do not name signals `left`, `top`,
  `right`, `bottom`, `width`, …**: a signal named `left()` shadows the anchor line, every
  `anchors.left: parent.left` of a child then fails ("Unable to assign a function to a property")
  and the child has no width. That one blanked three onboarding pages.
- `OnboardingController.nextStep()` emits synchronously; `previousStep()` emits after 500 ms.
- A step always opens on its `initialFocusItem` (`lastFocusItem` is reset on entry): Terms must
  start on *Cancel*.
- Language/country/timezone steps show a `PopupList` that owns the input; they hide it on
  `stepLeft()` and show it again on `stepEntered()`. A list left open on a hidden step keeps its
  search field fighting for the focus with the next step (the keyboard re-focuses it). `BACK`
  for these steps is bound on the list's own `ButtonNavigation`.
- `PopupList.reload()` keeps an entered search term applied.
- The profile form (`ProfileAdd`) is already `"visible"` when the profile step is entered (the
  profile list shows it during creation), so the step calls `profileAdd.focusForm()` explicitly.
- The dock/integration setup popups and the terms popup take the input themselves; `BACK`
  closes them instead of leaving the step behind them.
- `Finish.qml` is a `Flickable` with plain positioners inside. A `QtQuick.Layouts` layout inside a
  box that is sized from the layout's implicit height is reported as a binding loop; a stale
  `contentY` beyond a shrinking content leaves a blank screen — `contentY` is clamped on
  `contentHeight` changes.

## 7. Help overlay (`components/help-overlay/`)

Hosted by a `Loader` in `MainContainer.qml` **and** `NoPage.qml` (`z: 10`, above the status bar).
`Base.qml` takes the input on completion and re-takes it (deferred) when its host container ends
up in front; `LEFT`/`RIGHT` page, `OK`/`BACK`/`HOME` close. Tips are QML (`Tip.qml`) with
`qsTr()` strings — they used to be PNGs with English text baked in.

## 8. Desktop testing

- `UC_MODEL=DEV` opens a 480x850 window plus the button simulator window. The simulator window
  is created with `Qt.WindowDoesNotAcceptFocus`; the main window must be the active window for
  path 2 to work (`Window.activeFocusItem` is null in an inactive window).
- `UC_MODEL=UCR2` or `UCR3` on a desktop is not supported: it uses the screen geometry and, for
  `UCR2`, rotates the UI (the device panel is landscape). Use `DEV`.
- A held button simulator area repeats like the device keypad: one press, auto-repeat presses
  after 600 ms and then every 150 ms, one release. A held key of the computer keyboard repeats
  too, but with the desktop's own delay and rate, and as release/press pairs.
- In `DEV`, Escape is BACK: `InputController` replaces every Escape key event with the `Key_Exit`
  event of the BACK button, so both paths see BACK as on the device, and a popup that would close
  on Escape does not. Backspace and the keypad Enter act as no button.
- The button simulator's key events carry the key's name as text (`QKeySequence(key).toString()`
  in `InputController::sendKeyEvent()`: "Media Rewind" for PREV, "Exit" for BACK); the device's
  evdev keymap sends the remote's buttons without text. Code that turns key text into characters
  (the `WebView` item) must not trust the text of a Qt special key (`Qt::Key_Escape` and above).
- macOS blocks synthetic keystrokes (`osascript`) without Accessibility permission for the
  terminal. For scripted walks a temporary hook in `main.cpp` that reads key names from a file
  and calls `InputController::emitKey()` (which sends a real `QKeyEvent` to the window, so both
  paths run) worked well, together with `QQmlExpression` evaluations for inspecting the live
  object tree. Keep such hooks out of commits.
- Watch the QML log for `Unable to assign a function`, `Binding loop detected`,
  `ReferenceError`; each of these hid a real breakage during this work. `uc.ui.input` at info
  level logs every owner change (`ACTIVE CONTROL -> <item> <its QML file>`; a popup's content item
  is named by the file of its first QML child) and every BACK and HOME press with its owner, at
  debug level every other key with its owner.
- The screen stack logs at info level as well (`qml` category): the screens main.qml loads into
  its second and third containers and closes (`Loading second container …`, `Third container
  closed …`), the charging screen with the reason it came up and the owner it returns to, and the
  main screen's state and opacity whenever it gets the input back or HOME reaches it. Every entity
  screen hides the main screen while it is open (`entities/BaseDetail.qml`); one opened on top of
  another screen shows it again only if it found it shown. A main screen that owns the input with
  nothing open on top of it while it is hidden is a black screen that no key and no touch leaves:
  it shows itself and logs the warning `Main screen hidden with nothing open on top of it`, which
  names a path that is still broken. A screen in the third container moves the second container out
  of view while it is open, and only its closing moves it back: main.qml's
  `unloadSecondAndThirdContainer()`, which drops both screens without closing them (an activity
  started through the API), moves it back itself and logs `Second container moved back into view`.

## 9. Checklist for a new keypad-navigable screen

1. Decide the idiom (section 4) and stick to it for every key.
2. Take the input when the screen is in front, release it when it leaves; never assign
   `defaultConfig` on a base that already declares one — extend it.
3. Draw every selection with `Components.Selectable` in the style of the screen's kind (section
   5); a highlight of your own binds to `ui.keyNavigationActive`.
4. Set `initialFocusItem` (focus chain) or reset the selection on entry (button navigation).
5. Set `scrollTarget` for a page taller than the display; make sure long translations
   (German, French, Dutch) do not push the last control off screen.
6. If a key press changes the screen and moves the focus, defer the hand-over.
7. Every layer that takes the input declares `BACK` **and** `HOME`; check both on every popup the
   screen can open — including a drawer or sheet that opens inside the page.
8. A form whose text field has the focus gets no `DPAD_MIDDLE` handler.
9. Run it, read the QML log, and walk it with the keypad — both after opening by touch and by key.
10. Run `./design-check.sh` (text sizes and colour tokens, `docs/design-system.md` section 8); CI runs
    it on every pull request that touches QML.
