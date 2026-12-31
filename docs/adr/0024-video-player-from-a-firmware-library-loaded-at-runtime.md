# ADR 0024 — The video player comes from a firmware library, loaded at runtime

|                |                                                                                                     |
| -------------- | --------------------------------------------------------------------------------------------------- |
| **Status**     | Proposed                                                                                            |
| **Supersedes** | — (none)                                                                                            |
| **Date**       | 2026-12-31                                                                                          |
| **Deciders**   | Markus Zehnder                                                                                      |
| **Related**    | [0003](0003-static-aarch64-binary-from-the-public-toolchain.md), [0022](0022-web-engine-from-a-firmware-library-loaded-at-runtime.md), [0023](0023-the-ui-executes-the-commands-the-core-routes-to-it.md), OpenSpec change `video-stream-entity` |

## Context

The UI is to show the picture of cameras (video stream entities). The firmware has a media framework, GStreamer, with
the network, decoder and GPU code this needs. The static Qt of the toolchain image has none, and its multimedia module
could not use the firmware's plugins from a static binary. ADR 0022 loads the web engine from a firmware library at
runtime and asks for a decision of its own for every other library.

## Decision

- **The UI plays video streams with the firmware's `libucvideo.so.1`**, loaded at runtime under the rules of ADR 0022:
  a plain C interface with an API version, its header copied into the repository, loaded on first use and never on the
  start-up path, optional everywhere, and never linked.
- **The library does the whole playback:** connecting, logging in, connecting again, decoding, and the conversion to
  a picture the GPU can use. The UI only draws that picture and shows the state.
- **The UI declares `video_stream` to the core when the library file is installed.** It isn't loaded for that. A
  library that turns out to be unusable stays declared: opening a video stream then shows a message, and `open` is
  refused with 503.
- **Its threads are its own,** unlike the web engine's: its callbacks only post to the GUI thread, and it doesn't need
  Qt's GLib event dispatcher.

## Consequences

- **Easier:** the binary has no media code, and new stream types and fixes come with the firmware. An older firmware,
  the simulator and a `no-webview` build run as before; the core reports their video streams `UNAVAILABLE`.
- **Harder / accepted:** what can be played depends on the firmware. The library and GStreamer run in the UI's process:
  a crash there ends the UI. Video can't be checked in the desktop simulator without the library.
- **Licences:** the library and GStreamer are firmware components; the repository only holds the library's header
  (ADR 0004).
