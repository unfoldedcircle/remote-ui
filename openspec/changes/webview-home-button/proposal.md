## Why

In the fullscreen web view HOME always closes the page and shows the home screen, also when the web view sends every
other button to the page. A business web app needs HOME (and BACK, which the button mapping already offers) inside the
page. It can't get HOME today. Handing HOME to the page must not lock the user in: a web page that takes every button
would leave no way out but the navigation bar or `window.close()`.

## What Changes

- HOME becomes a button of the button mapping of the fullscreen web view, on both models. Its default action is the
  new web view function `home`, which closes the web view and the screen it was opened on, as HOME does today. `pass`
  is no action of HOME: the core refuses it, and the UI ignores it like an invalid action.
- With another action than `home`, for example the new key `BrowserHome` for a page that handles HOME itself:
  - a long press of HOME (800 ms) always closes the web view and the screen below, whatever HOME's action. This can't
    be changed;
  - a short press runs HOME's action when HOME is released: a key is pressed and released then, and a held HOME doesn't
    repeat.
- The new web view function `home` can be given to any button; the new key `BrowserHome` can be sent by any button.
- Settings > Web view > Buttons lists HOME after BACK, without "Normal function" in its list, and says below the list
  that a long press of HOME always goes home.
- BACK is unchanged: it keeps its actions and has no long press of its own.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `webview-entity`:
  - "Fullscreen web view keys and controls", "Buttons of the button mapping", "Default actions of the buttons" and
    "Function action of a button" name HOME and the `home` function;
  - new requirement "HOME in the fullscreen web view": no `pass`, the long press, the short press at the release.
- `settings-menu`: "Web view buttons page" lists HOME, "Changing a button" leaves "Normal function" out for HOME.

Both capabilities' requirements come from the change `webview-entity`, which is shipped but not archived yet. It is
archived first; this change's deltas apply on top.

## Impact

- **Hardware models:** Remote Two and Remote 3 alike, and the desktop simulator.
- **Core-API:** `WebviewButton` `HOME`, `WebviewButtonFunction` `home`, `WebviewButtonKey` `BrowserHome`, in the global
  settings (`get_webview_cfg`, `set_webview_cfg`, `configuration_change`), the `buttons` option and the user overrides
  of a web view (core-api WebSocket 0.55.0, REST 0.62.0, Integration-API 0.21.0). The core reports HOME with its default
  and refuses `pass` for it. UI and core ship in the same firmware release (ADR 0005).
- **Web view library:** none. `BrowserHome` is the keysym XF86HomePage with the keycode of `KEY_HOMEPAGE`, which WebKit
  maps to the `key` and `code` `BrowserHome`.
- **Code:** `src/ui/entity/webviewButtons.*`, `src/ui/entity/webviewController.cpp`, `src/webview/webviewinput.cpp`,
  `src/qml/components/entities/webview/deviceclass/Webview.qml`, `src/qml/settings/settings/WebViewButtons.qml`.
- **Tests:** the existing targets `testWebviewEntity`, `testWebviewController`, `testWebViewInput`,
  `testWebViewEntityScreen`, `testWebViewSettings` and `testWebViewHome`. No new target.
- **Third-party code and assets:** none.
- **Docs:** `docs/webview.md`, `CHANGELOG.md`, `resources/translations/en_US.ts` (three new strings).
