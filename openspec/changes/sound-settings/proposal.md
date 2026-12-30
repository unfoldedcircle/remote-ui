## Why

The remote has one volume setting, for the sound effects. The spoken answer of a voice assistant always plays at full
volume, and nobody can turn down the sound of a web page on the remote. A web page that plays sound goes on while the
display is off or another screen covers it, with no way to choose. The core gets a setting for each of the three.

## What Changes

- Settings > Sound & Haptic gets the sliders "Speech volume" and "Web page volume", 0 to 100, default 80.
- Settings > Web view gets the switch "Background playback", off by default.
- A spoken answer plays at the speech volume the setting has when the answer starts.
- The web page volume and the background playback go to the web view library once it is initialised, before the first
  web view is created, and at every change the core reports.
- Each sound setting is sent alone. A core without the new settings takes the sound effects switch and their volume only
  together: they still go together there.
- With a core or a web view library that has no such setting, its row is hidden.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `device-configuration`: the speech volume and the web page volume; what `set_sound_cfg` sends.
- `settings-menu`: the two sliders and the switch, and when they are hidden.
- `voice-assistant`: the volume of the spoken answer.
- `webview-entity`: the volume of the pages and the playback of hidden pages. Its requirements come from the change
  `webview-entity`, which is shipped but not archived yet. It is archived first; this change's deltas apply on top.

## Impact

- **Hardware models:** Remote Two and Remote 3 alike. The desktop simulator has no web view library and shows no row for
  the web pages.
- **Core-API:** `speech_volume` and `webview_volume` (integers 0 to 100, default 80) in the `sound` section of
  `get_configuration`, `configuration_change` and `set_sound_cfg`, which then takes each field alone;
  `background_playback` (`pause`, the default, or `continue`) in `get_webview_cfg`, `set_webview_cfg` and the `webview`
  section of `configuration_change`. No released core has them yet; the maintainer approved relying on them.
- **Web view library:** 0.12.0 with `uc_webview_global_set_volume()` and `uc_webview_global_set_background_playback()`,
  resolved as optional functions. An older library works as before.
- **Loudness after the update:** a spoken answer plays at 80 instead of 100 until the user changes it, also with a core
  without the setting.
- **Code:** `src/core/`, `src/config/config.*`, `src/voice.*`, `src/webview/webviewlibrary.*`,
  `src/ui/entity/webviewController.*`, `Sound.qml`, `WebView.qml`.
- **Third-party code and assets:** none.
- **Docs:** `docs/webview.md`, `CHANGELOG.md`, `resources/translations/en_US.ts` (four new strings).
