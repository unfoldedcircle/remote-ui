# Tasks

One phase plus verification: the change is small and its files depend on each other (the screen reads the mapping the
C++ provides). It needs the remote-core change that reports and accepts HOME (core-api `WebviewButton` `HOME`), which
ships in the same firmware release.

## 1. HOME in the button mapping

- [x] 1.1 `src/ui/entity/webviewButtons.h` / `.cpp`: HOME after BACK in the common buttons, default function `home`,
      the function `home`, the key `BrowserHome`, and `allows()`: no `pass` for HOME, used by `parse()` and
      `withDefaults()`.
- [x] 1.2 `src/ui/entity/webviewController.cpp`: `setButtonAction()` refuses `pass` for HOME.
- [x] 1.3 `src/webview/webviewinput.cpp`: `BrowserHome` in `kPageKeys` (XF86HomePage, keycode 180).
- [x] 1.4 `src/qml/components/entities/webview/deviceclass/Webview.qml`: the `home` function; HOME through the mapping;
      the `long_press` of HOME when its action isn't `home`; a default HOME without `long_press`, like BACK.
- [x] 1.5 `src/qml/settings/settings/WebViewButtons.qml`: the name of HOME, the name of `home`, no "Normal function"
      for HOME, the text below the list about the long press.
- [x] 1.6 Tests in the existing targets, no new target or registration:
  - `testWebviewEntity`: the buttons of each model, the defaults, the counts, `pass` for HOME dropped;
  - `testWebviewController`: HOME in the settings, `pass` for HOME refused, a key for HOME sent;
  - `testWebViewInput`: `BrowserHome`'s keysym and keycode;
  - `testWebViewEntityScreen`: the default HOME at the press, a key for HOME at the release, the long press, `home`
    on another button;
  - `testWebViewSettings`: the HOME row, its actions without "Normal function", the text below the list;
  - `testWebViewHome`: a held HOME that is sent to the page still closes the web view and the screen below.
- [x] 1.7 `docs/webview.md`: HOME in the button mapping, the long press, the `home` function, the counts.
- [x] 1.8 `resources/translations/en_US.ts`: the three new strings (lupdate).
- [x] 1.9 `CHANGELOG.md` entry, in the same commit.

## 2. Verification

- [x] 2.1 `make test` (all targets), `./cpplint.sh`, `./design-check.sh`, the desktop build.
- [ ] 2.2 On a device, with the key test page of core-api as the web view and HOME mapped to `BrowserHome`: a short HOME
      logs `BrowserHome` (`code` `BrowserHome`, `keyCode` 172) and the web view stays; a held HOME goes to the home
      screen; with the default, HOME goes home at the press.
