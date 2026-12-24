## Why

What a held key sends depends on the screen, not on the device that receives it
([#134](https://github.com/unfoldedcircle/remote-ui/issues/134)):

- MUTE, PLAY, DPAD_MIDDLE, a colour key or POWER held on a control screen toggles its entity with
  every auto-repeat, about seven times a second.
- The activity bar on the main screen sends a plain command per auto-repeat, also to an IR remote
  and to a receiver with `press_and_hold`, and never a stop.
- A media player without `press_and_hold` is flooded with plain commands in an activity and gets
  one step only on its own screen. It never learns that the key was released.
- A tap on a remote without `press_and_hold` sends a `remote.stop_send` although nothing was held.
- A screen that closes during a hold leaves the device repeating.

Two command rules are wrong as well ([#135](https://github.com/unfoldedcircle/remote-ui/issues/135)):

- A simple command is always wrapped into `remote.send`, which only a remote with the feature `send`
  has. The others have `remote.send_cmd`.
- Every `remote.send` with a `repeat` param is taken for a repeat of a held button. A configured
  command with `repeat` is therefore sent twice on a double tap, not resent after a wakeup, and its
  failure is not shown.

A further step to native key repeat ([#69](https://github.com/unfoldedcircle/remote-ui/issues/69)).

## What Changes

- **The receiving entity decides**, on every screen, what the press, the auto-repeats and the release
  send. A remote or media player with `press_and_hold` and an IR remote take a tap or a hold; every
  other receiver gets the command on the press.
- **Only eight buttons repeat** for a receiver without hold support: volume, D-pad directions and
  channel. Every other button sends its command once per press.
- **`press` and `stop_send` for every remote and media player** that repeats a held command, with or
  without the feature. A tap sends no stop.
- **A hold always ends**, also when the screen closes or the release is lost.
- **Power commands are always a tap**, on every button and every touch.
- **MUTE and PLAY** of a press-and-hold media player are a tap or a hold too.
- **A touch hold on an activity page** works for every media player.
- **`remote.send` or `remote.send_cmd`** by the feature `send` of the remote.
- **Only the UI's own repeats and stops** are never suppressed, never resent and silent on failure.
  Every configured command is an ordinary command.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `entity-commands`: the common rule of a held button, power commands, and which commands are
  repeats.
- `remote-entity`: the send command by feature, and the held button by the common rule.
- `media-player`: the detail screen and the media browser by the common rule.
- `activities`: the button mapping, the page items and the activity bar by the common rule.
- `pages`: held keys of the activity bar.
- `key-navigation`: the repeat fallback of `pressed` on a control screen and on the activity bar.

## Impact

- **Core-API:** no new message. `press` and `media_player.stop_send` for a media player *without*
  `press_and_hold` need a core that removes `press` and acknowledges the stop for such a driver. A
  core up to v0.88.2-bt passes both on to the driver, which may then ignore a held key after its
  first step. UI and core have to ship together.
- **Code:** `HoldableEntity` (new), the shared base of `Remote` and `MediaPlayer`; the entity
  controller and its retry policy; `ButtonNavigation.qml`, `BaseDetail.qml`, `Page.qml`,
  `Activity.qml`, `Remote.qml`, `MediaBrowser.qml`; the button setup of the five media-player screens
  moves to `ScreenButtons.qml`.
- **Requests:** the entity list has no features, so an activity and the activity bar request each
  remote and media player they send to, as long as its features are unknown.
