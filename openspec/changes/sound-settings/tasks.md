# Tasks

## 1. Speech volume

- [x] 1.1 `src/core/`: `speech_volume` in the sound settings, `set_sound_cfg` with the changed fields only.
- [x] 1.2 `src/config/config.*`: the setting, whether the core has it, the writes for a core with and without it.
- [x] 1.3 `src/voice.*`, `src/main.cpp`: the volume in the arguments of the player, at the start of each answer.
- [x] 1.4 `src/qml/settings/settings/Sound.qml`: the "Speech volume" slider.
- [x] 1.5 Tests: `testVoice`; the new target `testSoundSettings` (`test/webview/CMakeLists.txt`).

## 2. Web page volume and background playback

- [x] 2.1 `src/webview/uc_webview.h` of library 0.12.0; the two optional functions in `webviewlibrary.*`.
- [x] 2.2 `src/core/`, `src/config/config.*`, `src/ui/entity/webviewController.*`, `src/ui/uiController.cpp`: the two
      settings from the core to the library and back.
- [x] 2.3 `Sound.qml`: the "Web page volume" slider; `WebView.qml`: the "Background playback" switch.
- [x] 2.4 Tests: `testUiEntityCommands`, `testWebviewController`, `testWebViewItem`, `testWebViewSettings`,
      `testSoundSettings`.
- [x] 2.5 `docs/webview.md`.

`CHANGELOG.md` and `resources/translations/en_US.ts` go with each phase.

## 3. Verification

- [x] 3.1 `make test` (all targets), `./cpplint.sh`, `./design-check.sh`, the desktop build.
- [ ] 3.2 The static device build (`make ucr2`).
- [ ] 3.3 On a device with a core and a firmware that have the settings:
  - a spoken answer plays at "Speech volume" 0, 20 and 80, also with the sound effects off;
  - a page that plays follows "Web page volume" at once, also after a restart of the UI;
  - "Background playback" off: a playing page pauses when the display goes off and when another screen covers it, and
    goes on when it shows again; on, set before the page opens: it keeps playing.
- [ ] 3.4 On a device with a released core and firmware: no new row shows, the sound effects and their volume can be
      changed, web views open.
