## 1. Entity

- [x] 1.1 `entity::VideoStream`, the core messages, declaration and commands in `WebViewController`; cases in
      `testWebviewController`.

## 2. Fullscreen video stream

- [x] 2.1 `VideoStreamPage.qml`, `Video_stream.qml`, `main.qml`, `Power::keepDisplayOn()`; `main.qrc`, `en_US.ts`.
- [x] 2.2 `testVideoScreen` with a stand-in library; replacing a web view in `testWebViewHome`.

## 3. Widget

- [x] 3.1 `VideoStreamWidget.qml`, `Activity.qml`; case in `testVideoScreen`.

## 4. Verification

- [x] 4.1 `make test`, `./cpplint.sh`, `./design-check.sh`, `make ucr2`, `CHANGELOG.md`.
- [ ] 4.2 Remote with the library: picture, landscape, BACK and HOME on top of an activity, `open` with `duration` from
      display off, `keep_awake`, display off and on, widget and page change, wrong login, camera off.
