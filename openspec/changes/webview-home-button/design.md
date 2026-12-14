## Context

See proposal.md, "Why". The button handling of the fullscreen web view is described in `docs/webview.md`, "Buttons of
the fullscreen web view".

### Current State Analysis (commit `e833136`, `main`)

**The button mapping.**

- `entity::WebviewButtons` (`src/ui/entity/webviewButtons.cpp`) owns the buttons of a model, the defaults and the valid
  actions:
  - 14 common buttons, 3 more on the Remote 3, 4 more on the Remote Two (`commonButtons()`, `:18`);
  - 19 functions and 36 keys;
  - `defaultAction()` (`:111`), `parse()` (`:166`) and `withDefaults()` (`:182`).
- HOME, POWER and VOICE are no button of the mapping: `parse()` drops them as unknown buttons, and
  `WebViewController::setButtonAction()` (`src/ui/entity/webviewController.cpp:315`) refuses them.
- Settings > Web view > Buttons (`src/qml/settings/settings/WebViewButtons.qml`) lists
  `WebViewController.buttonIds`, which has no HOME.

**The fullscreen web view's keys** (`src/qml/components/entities/webview/deviceclass/Webview.qml`):

- `keyConfig()` (`:305`) gives every mapped button `pressed`, `pressed_repeat` and `released`, which call
  `pressButton()`, `repeatButton()` and `releaseButton()`.
- It then appends a fixed HOME entry (`:346`) whose `pressed` and `long_press` both call `goHome()`.
- `goHome()` sets `closeToHome`, and `main.qml` then closes the screen below as well (`:692`,
  `closeScreenBelowWebView()` at `:210`).
- `Component.onCompleted` (`:362`) replaces BaseDetail's default BACK with one that has no `long_press`.

**`ButtonNavigation`** (`src/qml/components/ButtonNavigation.qml`):

- `hasConfig()` (`:387`) looks for a handler type in `overrideConfig`, then in `defaultConfig`. A `long_press` of the
  default configuration counts for a key whose override entry has none.
- With a `long_press`, `onKeyPressedFor()` (`:478`) starts an 800 ms timer (`:540`) and ignores the auto-repeats.
  `onKeyReleasedFor()` (`:512`) runs `pressed` when the timer is still running, then `released`.
- BaseDetail's default HOME (`src/qml/components/entities/BaseDetail.qml:158`) has `pressed` and `long_press`, both
  closing the screen.

**The key of a page:** `kPageKeys` (`src/webview/webviewinput.cpp:65`) maps the 36 `KeyboardEvent.key` names to a
keysym and keycode (`BrowserStop` at `:82`).

## Goals / Non-Goals

**Goals:**

- HOME has an action of the button mapping, like BACK; its default does what HOME does today.
- A user can always leave a fullscreen web view, whatever the page and the mapping do with the buttons.

**Non-Goals:**

- A long press of BACK, or of any other button. BACK keeps its actions and acts at its press.
- A configurable long press. The long press of HOME is fixed.

## Decisions

### D1: HOME is a button of the mapping without `pass`

HOME joins the common buttons after BACK, with the default function `home`. `pass` would give HOME its function on the
screen below, which is "close that screen": half of what `home` does, and no use to a page. The core refuses `pass` for
HOME; the UI drops it in `parse()` and `withDefaults()` like an invalid action (ADR 0018), so the next source applies.
`WebviewButtons::allows()` holds this rule, and `setButtonAction()` uses it as well.

Alternative: a fixed HOME with a separate "page handles HOME" option. That would be a second mechanism next to the button
mapping, for one button, and still need the long press.

### D2: The long press of HOME, only when HOME doesn't go home

`keyConfig()` adds a `long_press` that calls `goHome()` to the HOME entry when HOME's action isn't the function `home`.
`ButtonNavigation` then runs HOME's action at the release. A key goes down and up at once, and a held HOME doesn't
repeat. The page can't tell a press from a hold, which is the price of the long press: it is the user's only sure way
out.

With `home`, the entry has no `long_press`, and HOME goes home at its press as today. A long press there would only
delay every HOME press to its release. Because `hasConfig()` falls back to the default configuration,
`Component.onCompleted` replaces BaseDetail's default HOME with one that has no `long_press`, as it does for BACK.
Otherwise BaseDetail's `long_press` would defer the press and close the web view after 800 ms without going home. That
default is used only while the entity is unavailable.

The 800 ms are `ButtonNavigation`'s, the same as every other long press of the UI.

Alternatives:

- A long press for BACK too. Not requested: HOME is the way out, BACK stays a normal button of the mapping.
- A timer of the screen itself, so that a key could go down at the press. That would be a second long-press
  implementation next to `ButtonNavigation` (ADR 0007, one idiom per screen).

### D3: The `home` function and the `BrowserHome` key

`home` calls `goHome()` from any button. `BrowserHome` is keysym XF86HomePage (`0x1008ff18`) with the keycode of
`KEY_HOMEPAGE` (172 + 8), the browser's home key. WebKit maps it to the `key` and `code` `BrowserHome` and the
`keyCode` 172, like `BrowserBack` and `BrowserStop`. The existing key `Home` is the keyboard's Home, which scrolls to the
top.

## Risks / Trade-offs

Failure Mode Analysis (input ownership):

- [A page that takes HOME traps the user] → The long press is added for every action other than `home`, from the same
  binding that maps HOME. `testWebViewHome` holds HOME over the rename dialog and the profile page.
- [BaseDetail's `long_press` takes over the default HOME] → The screen's default HOME has no `long_press` (D2).
  `testWebViewEntityScreen` checks that the default HOME goes home at the press.
- [A short HOME with a key action leaves a key down in the page] → The press and the release run together at the
  release; after a long press nothing is pressed, and `releaseButton()` finds no pressed entry.
- [A dialog of the page, or the on-screen keyboard, is open] → Unchanged: they take the input and handle HOME
  themselves, so HOME cancels the dialog or hides the keyboard.
- [`pass` for HOME from an older backup or a driver] → Dropped like an invalid action; the global setting or the default
  applies.

Resource impact: none. The long press uses `ButtonNavigation`'s existing timer object, only while HOME is held. There
is no new timer, polling or memory. A short HOME with another action than `home` reaches the page at its release
instead of its press. That is the intended trade-off (D2), and the 20 ms input-to-command budget is measured from the
release, as for every other key with a long press.

## Migration Plan

- No migration. The core reports HOME with its default `home`, which behaves as HOME did.
- Verification target: unit tests for the logic and the screen (offscreen). The physical HOME and the key a page
  receives are checked on a device with the key test page of core-api (`tools/webview-test-pages/key-input.html`).
  The desktop simulator's button window sends HOME as well.

## Open Questions

- None for the UI. WebKit's `key` and `keyCode` for `BrowserHome` are confirmed on the device with the key test page.
