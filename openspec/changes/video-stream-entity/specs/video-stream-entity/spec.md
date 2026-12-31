## ADDED Requirements

### Requirement: Declaration and commands of video streams
The UI SHALL name `video_stream` in `set_ui_info` only while the firmware's video library is installed. It SHALL answer
`open` and `close` when it has accepted them: 400 for an unknown command, 404 for an unknown video stream, and 503 for
`open` during the onboarding or without a usable library.

#### Scenario: Firmware without the video library
- **WHEN** the UI connects to the core on a firmware without the video library
- **THEN** `set_ui_info` does not name `video_stream`

#### Scenario: Open while a web view is shown
- **WHEN** the core sends `open` for a video stream while a fullscreen web view is open
- **THEN** the web view closes and the video stream opens on top of the same screen

### Requirement: Address and secrets
The UI SHALL connect to the `url` option, or ask the core with `get_video_stream_source` at every connection when there
is none. The login and the certificate exception SHALL be used for the still picture only on the host of `url`, or on its
own host when there is no `url`. Secret values and addresses SHALL NOT be logged and SHALL NOT be readable in QML.

#### Scenario: Interrupted stream with an address on demand
- **WHEN** a playing stream without a `url` option is interrupted, or the camera refuses its address from then on
- **THEN** the UI ends the connection, asks for the address once more after a pause and connects to the new one

#### Scenario: Integration still connecting
- **WHEN** the core answers 503 without the reason of a device
- **THEN** the UI asks again for half a minute before it shows a message

### Requirement: Fullscreen video stream
The fullscreen video stream SHALL show the picture with the effective `fit` and `landscape` options, and the entity's
still picture until the first picture. A tap SHALL show or hide the buttons to turn the picture and to close it. BACK
SHALL close it, HOME also the screen below it; every other button SHALL keep the mapping of the screen below.

#### Scenario: Volume on top of an activity
- **WHEN** a video stream is open on top of an activity and the user presses VOLUME_UP
- **THEN** the volume of the activity's device changes

#### Scenario: Open with a duration
- **WHEN** `open` has the duration 30 and nobody touches the remote
- **THEN** the video stream closes after 30 seconds

#### Scenario: Input during the duration
- **WHEN** the user touches the screen or presses a button before the duration is over
- **THEN** the video stream stays open

### Requirement: Display while a video stream is shown
The UI SHALL restart the display timeout for `keep_awake` seconds after the last touch or button press while the
stream plays or connects fullscreen, and while a duration runs, but only in the power mode `Normal`. It SHALL have no
connection to the camera while the display is off, and connect again when it is on.

#### Scenario: The user turns the display off
- **WHEN** the display goes off while `keep_awake` runs
- **THEN** the stream ends and the UI does not turn the display on

### Requirement: Failed video stream
A video stream that can't be shown SHALL show one message with its reason, and in the fullscreen view "Try again", which
OK presses too.

#### Scenario: Unsupported stream
- **WHEN** the video library reports an unsupported format
- **THEN** the message is "This stream format isn't supported yet"
