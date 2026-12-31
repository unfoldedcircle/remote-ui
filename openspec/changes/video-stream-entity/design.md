## Context

At commit 434e384 the QML item `VideoStream` plays a source with `libucvideo.so.1`, and no screen uses it. The web view
entity has everything around it: declaration, command requests, secret options, a fullscreen screen above any other
screen, and a widget.

## Goals / Non-Goals

**Goals:** the video stream entity as the Core-API describes it, with as little new code as possible.

**Non-Goals:** sound and its control; a picture on the tile of a profile page.

## Decisions

### D1: `WebViewController` serves both entity types

There is one `set_ui_info`, one `entity_command` request and one open fullscreen view at a time. A second controller
would need a third class to share them.

### D2: One page item for the fullscreen view and the widget

`VideoStreamPage.qml` connects, asks for the address, and shows the still picture, the spinner and the message. The
spinner and the message are those of the web view (`WebViewLoadIndicator.qml`).

### D3: The screen's buttons are the mapping of the screen below

A video takes no input. The screen copies the button configuration of the activity or of the page header, without BACK
and HOME. The web view's button mapping isn't needed.

### D4: The display timeout is restarted every 3 seconds

`set_power_mode` `NORMAL` restarts it in the core. It is only sent in the power mode `Normal`: in every other mode it
would undo a display-off or a standby the user asked for. The shortest display timeout is 10 s, and the display is
dimmed after half of it.

### D5: An address on demand is asked for at every connection

Also when a stream that had a picture is interrupted or its address expired: the player ends, and the new address is
asked for after a pause of 2 seconds. An address that never had a picture is not asked for again. The answer 503 is asked
for again for half a minute, since an integration may still be connecting after a wake-up.

## Failure Mode Analysis

| Failure | Effect |
| ------- | ------ |
| No library, other API version, `no-webview` build | Not declared, or the message "This remote cannot show video streams" |
| Older core | No `video_stream` entity; it ignores the declared type |
| Display off while an address is requested | The answer is dropped; asked for again when the display is on |
| `open` while a web view is open | The web view closes first, then the video stream opens |

## Risks / Trade-offs

- [The still picture is a second player while the stream connects] → it ends with the first live picture.
- [Resources] → no player while nothing is shown; memory and frame rate are measured on a device.

## Verification

Unit tests with a stand-in library (`testVideoScreen`), and a Remote with the library for the picture.
