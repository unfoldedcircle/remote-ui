## Why

A camera or door station can only be shown through a web page today. The core gets an entity type for it,
`video_stream`, whose picture and commands are the UI's work, like those of a web view.

## What Changes

- The UI knows the entity type `video_stream` with its options, and declares it to the core while the firmware has the
  video library.
- A fullscreen video stream, opened from a tile, from the entities of an activity or with `video_stream.open`.
- A video stream widget for activity pages.
- Not included: sound, and stream types the library doesn't support yet. They show a message.

## Capabilities

### New Capabilities

- `video-stream-entity`: declaration and commands, address and secrets, fullscreen video stream, display and messages.

### Modified Capabilities

- `activities`: video stream widget on activity pages.

## Impact

- `src/ui/entity/videoStream.*`, `webviewController.*`, `src/core/`, `src/system/power.*`; `VideoStreamPage.qml`,
  `VideoStreamWidget.qml`, `Video_stream.qml`, `main.qml`, `Activity.qml`.
- Remote Two and Remote 3. It needs a core with `video_stream` entities and a firmware with `libucvideo.so.1`; without
  one of them nothing changes.
