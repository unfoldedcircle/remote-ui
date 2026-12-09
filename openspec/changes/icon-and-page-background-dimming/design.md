## Context

See proposal.md for why.

### Current State Analysis (commit 4344748)

Entity tile icon (`src/qml/components/entities/Base.qml`):

- The icon has one opacity binding, `opacity: entityBaseContainer.iconOn ? 1 : 0.4`
  (`Base.qml:477`). `iconOn` is set per entity type in `build()`.
- `iconOn` is set in 11 places. Three of them change in this change:
  - Climate: `state !== ClimateStates.Off` (`Base.qml:308`).
  - Media player: `state !== MediaPlayerStates.Off` (`Base.qml:346`).
  - Activity: `state === ActivityStates.On` (`Base.qml:374`).
- Every other type with an on/off state lights its icon only in its "active" state, so it is
  already dimmed while Unavailable. Macro, Sensor, Select, Number and Webview are always lit.
- `Unavailable` is the value 0 of every state enum: `ClimateStates` (`climate.h:41`),
  `MediaPlayerStates` (`mediaPlayer.h:115`) and `ActivityStates` (`activity.h:32`).
- The on/off control of the tile (`button.checked`) has its own binding. This change does not
  touch it.
- The media artwork that replaces the icon (`Base.qml:491`) is never dimmed. That stays.

Profile page header (`src/qml/components/Page.qml`):

- The header background image is covered by a black `Rectangle` at a fixed `opacity: 0.7`
  (`Page.qml:258-261`).
- After it come a `LinearGradient` to black from 60 % of the header height (`Page.qml:263-272`)
  and an `OpacityMask`. Both stay.

The page data path has no field for a dim today:

- `core::Page` has `name`, `id`, `profileId`, `image`, `items` and `pos` (`core/structs.h:41`).
- `image` is parsed in 4 places in `core/core.cpp`: `get_pages` (`:2051`), `get_page` (`:2093`),
  the `new` page event (`:2955`) and the `change` page event (`:2984`).
- `ui::Page` is built from it in `uiController.cpp:701` (page list) and `:866` (new page).
  `onPageChanged` updates name and image in place (`uiController.cpp:876-877`).
- `ui::Pages` exposes the image as role `pageImage` (`pages.cpp:62, 86, 103`), updated by
  `Pages::updatePageImage` (`pages.cpp:177`).
- A `change` event without `image` clears the image: `core::Page::image` stays empty and
  `onPageChanged` writes it. A page event carries the whole page.

There is a related rule: `Resources::getPageBackground` (`resources.cpp:242-249`) normalises the
`dim` of an activity or remote UI page background. It clamps the value to 0–80 and gives 40 when
the value is missing, not numeric or not finite. It is tested in `test/ui/test_resources.cpp`.

## Goals / Non-Goals

**Goals:**

- Normalise `image_dim` once, in C++, with a unit test (ADR 0009, ADR 0012). QML only binds the
  result.
- Keep every page that has no `image_dim` exactly as it looks today.

**Non-Goals:**

- A setting for the bottom fade or the opacity mask of the header.
- Sending `image_dim` from the remote. The remote neither sets page images nor their dim, and
  `Core::updatePage` does not send fields it is not given.
- Changing the dimming of the remote, switch, light, cover or button tiles, or of Unknown states.

## Decisions

### D1: The icon rules stay in the `iconOn` bindings

- Activity: `state !== ActivityStates.Unavailable`.
- Climate: `state !== ClimateStates.Off && state !== ClimateStates.Unavailable`.
- Media player: `state !== MediaPlayerStates.Off && state !== MediaPlayerStates.Unavailable`.

These are presentation bindings on a state the core reports. They have no logic that a C++ test
could add to (ADR 0012).

Alternative considered: one shared helper "is this entity active", in C++. It would move all 11
type rules for a change to three of them. That is not what this request is about.

### D2: The page keeps its raw `image_dim`; `ui::Page` normalises it

- `core::Page` gets `QVariant imageDim`. Each of the four parse sites copies
  `map.value("image_dim")`, which is an invalid `QVariant` when the field is missing.
- `ui::Page` takes it in a setter, `setItemImageDim`, called right after the page is built. It
  stores the scrim opacity, which comes from a static `Page::imageDimOpacity(const QVariant&)`.
  It is not a constructor argument: a `QVariant` parameter before `parent` would silently accept
  the `this` that existing callers pass, as a boolean.
- The rules are those of `getPageBackground`, with a different default:
  - A numeric value that is finite gives `qBound(0, value, 80) / 100`. A numeric string counts as
    numeric, as `toDouble` reads it in `getPageBackground`. A boolean does not.
  - Anything else gives 0.7. An invalid value is logged with `lcPage` at debug level, as
    `getPageBackground` does.
- `Pages` gets the role `pageImageDim` and `updatePageImageDim(key, value)`.
- `onPageChanged` calls `updatePageImageDim` next to `updatePageImage`.
- `Page.qml` binds the scrim opacity to `pageImageDim`.

Alternatives considered:

- Normalise in `core.cpp` into a `qreal`. The core layer would then hold a UI default (70 %), and
  four parse sites would each call the helper.
- Call `Resources::getPageBackground` from QML. Its default is 40 %, it expects a `background`
  object and it resolves an image source the profile page does not need.
- Refactor the clamping of `getPageBackground` into a shared helper. The two defaults differ, and
  it would touch code that has nothing to do with this change.

### D3: A missing `image_dim` in a page event means 70 %

A `change` event carries the whole page, as the image handling relies on today. A page whose dim
was removed in the Web Configurator therefore goes back to the default. Keeping the previous value
when the field is missing would freeze a removed setting.

### D4: Tests

- `test/ui/test_models.cpp` tests `Page::imageDimOpacity` with a data-driven test:
  - missing gives 0.7;
  - 0, 20 and 80 give 0, 0.2 and 0.8;
  - 95 gives 0.8 and -10 gives 0;
  - `"30"` gives 0.3;
  - `"abc"`, NaN and infinity give 0.7.
- It also tests the `pageImageDim` role and `updatePageImageDim`, including an unknown key.
- `test/ui/CMakeLists.txt` already compiles `page.cpp` and `pages.cpp` for `test_models`.
- The QML bindings of D1 are checked in the simulator.

## Risks / Trade-offs

Failure Mode Analysis for Core-API event handling:

- [The core names the field differently, or sends it on another object] → The page falls back to
  70 %, the look of today. The field name `image_dim` is agreed with remote-core and the Web
  Configurator before this change is merged.
- [A `change` event carries only the changed fields] → It would also clear the image today (see
  CSA). D3 relies on the whole-page events of the current core. If the core starts sending partial
  events, image and dim are fixed together.
- [`image_dim` arrives as a string, null or an out-of-range number] → D2 clamps it or falls back
  to 70 %. The unit tests cover each case.

Other trade-offs:

- [An activity in Error or Timeout loses the dimmed look] → Its tile already shows the state text,
  and its screen header turns red. The icon is not the error indicator.
- [Climate and media player tiles dim while Unavailable] → This is a visible change for users
  whose integrations disconnect. It matches every other entity type, and the CHANGELOG lists it
  under "Changed".

Resource impact: one model role and one property binding per page header, and no new timers,
animations, images or Qt modules. The impact is negligible on CPU, memory, battery and frame rate.
The scrim was already drawn at a constant opacity.

## Migration Plan

- No data migration. Pages without `image_dim` keep 70 %.
- Rollback: revert the commit. A core that sends `image_dim` to an older UI is harmless, because
  the field is ignored (ADR 0018).
- Verification target:
  - Tile icons: the desktop simulator against the core-simulator. The states Off, Unavailable,
    Error and On can be produced there, and the change has no hardware or key navigation part.
  - `image_dim`: the unit tests first. Then the simulator, as soon as the core-simulator delivers
    the field, or a device with a core that supports it. Check 0, 20, 80, a missing field and a
    change event while the page is on screen.
