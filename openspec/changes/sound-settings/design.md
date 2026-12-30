## Context

See proposal.md, "Why".

### Current State Analysis (commit `64be068`, `main`)

- `Api::setSoundCfg(bool, int)` (`src/core/core.cpp`) sends `enabled` and `volume` with every change.
- `Voice` streams an answer into `ffplay -nodisp -autoexit -` (`src/voice.cpp`) and gives it no volume: 100 %.
- `WebViewLibrary::setGlobalSettings()` keeps the colour scheme and the certificate policy until the library is
  initialised and passes them then and on every change. `ensureInitialized()` runs before the first view is created.
- `WebViewController` owns the global web view settings and hides the library behind hooks for the unit tests.

## Goals / Non-Goals

**Goals:** the three settings of the core, applied by the UI and changed in its settings; a UI that runs as before with a
core or a web view library without them.

**Non-Goals:** a volume per web view or per page; changing the volume of an answer that is playing; pausing the sound a
page makes with the Web Audio API alone, which the library cannot.

## Decisions

### D1: A setting the core doesn't report has no row, and the UI uses the core's default

`Config` and `cfgWebview` keep apart whether the core reports a setting and its value. The rows follow the first. The
value is 80 for both volumes and `pause` for the background playback while the core reports none.

### D2: Each sound setting is a write of its own

`set_sound_cfg` carries only the changed field, so that a change doesn't reset a setting changed elsewhere meanwhile. A
core before these settings refuses a partial `set_sound_cfg`. It is recognised by the missing `speech_volume`, and gets
`enabled` and `volume` together as before.

### D3: The speech volume is an argument of the player

`ffplay -volume <0..100>` is a linear factor, like the volume of the sound effects. It is read when the answer starts:
the player has no way to change it later from outside. Alternative: a volume control of the audio system for the player
alone. That needs a firmware change for a few seconds of speech.

### D4: The page volume goes through `WebViewController`

It is a sound setting, so `Config` holds it. `WebViewController` passes it to the library with its other settings, behind
the same kind of hook, so it is tested without the library.

### D5: The library keeps both values, a refusal is logged once

A system without a page volume refuses every call. One log line tells it; the UI goes on passing changes, since the
library also refuses when a single write failed. No refusal keeps a web view from opening.

### D6: When the rows show

"Speech volume": the core reports it. "Web page volume" and "Background playback": the core reports it and the library
has the function. A library that has the function on a system without a page volume shows the slider without effect. The
UI learns that only when the library is initialised, and firmware and library ship together, so it is not handled.

## Risks / Trade-offs

Failure Mode Analysis (Core-API connection, input ownership):

- [The core refuses a volume, or is not connected] → The slider goes back to the setting; a refusal shows "Error setting
  sound volume".
- [The library is initialised before the configuration arrives] → It has the defaults until then, then the core's values.
- [A hidden row in the focus chain] → `KeyNavigation` passes over an invisible item to the one behind it.
  `testSoundSettings` and `testWebViewSettings` walk the pages with and without the rows.

Resource impact: none. No timer, thread or polling; one comparison per configuration change.

## Migration Plan

- No migration. The order of the releases is free: a row appears when core and library have its setting.
- Verification target: unit tests (offscreen) for the logic and the pages. The sound itself is checked on a device.

## Open Questions

None.
