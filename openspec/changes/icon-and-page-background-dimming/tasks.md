Groups 1 and 2 touch different files and can run in parallel. Group 3 needs both.

## 1. Tile icon dimming (QML only)

- [x] 1.1 `src/qml/components/entities/Base.qml`, `build()`:
  - Activity: `iconOn` is `state !== ActivityStates.Unavailable`.
  - Climate: `iconOn` adds `&& state !== ClimateStates.Unavailable`.
  - Media player: `iconOn` adds `&& state !== MediaPlayerStates.Unavailable`.
  - `button.checked` stays unchanged.
  - Verify in the simulator: an Off and an Error activity are lit and an Unavailable one is at
    40 %; an Unavailable climate and media player (no artwork) are at 40 %.
  - Checked on screen: an Off activity is lit. Unavailable climate and media player tiles could
    not be produced in the simulator (no Home Assistant); covered by review of the bindings only.
- [x] 1.2 `CHANGELOG.md`, "Unreleased" → "Changed":
  - An activity icon is no longer dimmed while the activity is off; it is dimmed only while
    unavailable.
  - Climate and media player icons are dimmed while unavailable, like the other entities.
  - Link feature-and-bug-tracker#557.

## 2. Profile page background dim (C++ and `Page.qml`)

- [x] 2.1 `src/core/structs.h`: add `QVariant imageDim` to `core::Page`. In `src/core/core.cpp`,
  set it from `image_dim` at the four page parse sites: `get_pages`, `get_page`, the `new` event
  and the `change` event. Verify that the build compiles.
- [x] 2.2 `src/ui/page/page.h/.cpp`:
  - Add the static `Page::imageDimOpacity(const QVariant&)`: clamp to 0–80 and divide by 100; give
    0.7 for a missing, non-numeric or non-finite value, and log an invalid value with `lcPage` at
    debug level.
  - Add a setter that stores the normalised value (no constructor argument, see design.md D2), and
    a getter.
  - Verify with the tests in 2.5.
- [x] 2.3 `src/ui/page/pages.h/.cpp`: add role `ImageDimRole` / `pageImageDim` to `data`,
  `setData` and `roleNames`, and add `Pages::updatePageImageDim(key, value)`. Verify with the
  tests in 2.5.
- [x] 2.4 `src/ui/uiController.cpp`:
  - Set `imageDim` when a page is built (page list and `onPageAdded`).
  - Call `updatePageImageDim` in `onPageChanged`.
  - Verify that the build compiles.
- [x] 2.5 `test/ui/test_models.cpp`:
  - A data-driven test of `Page::imageDimOpacity`: missing, 0, 20, 80, 95, -10, `"30"`, `"abc"`,
    NaN and infinity.
  - A test of the `pageImageDim` role and `updatePageImageDim`, including an unknown key.
  - Verify with `make test`, or `ctest -R testModels` in `test/build`.
- [x] 2.6 `src/qml/components/Page.qml`:
  - The header scrim `Rectangle` takes `opacity: pageImageDim`.
  - The gradient and the opacity mask stay unchanged.
  - Verify in the simulator, or on a device with a core that sends `image_dim`, that the header
    looks unchanged without the field.
- [x] 2.7 `CHANGELOG.md`, "Unreleased" → "Added": the dim of a profile page background image is
  set per page in the Web Configurator (`image_dim`, 0–80 %, default 70 %). Link
  feature-and-bug-tracker#557.

## 3. Checks

- [x] 3.1 Format the changed lines with `git clang-format`, then run `./cpplint.sh` and
  `./design-check.sh` without findings.
- [x] 3.2 Run `make test` and check that every unit test passes. Then run
  `git checkout resources/translations/` after the qmake build.
  - All pass; `testWebViewKeyboard` (`prevAsksToLeaveAndPrevAgainDoesNothing`) is flaky: it failed once
    and passed on a rerun. The change does not touch web view code.
- [x] 3.3 With a core that sends `image_dim`, check the scrim on screen: 0, 20 and 80, a missing
  field, and a `change` event while the page is on screen (`pages` spec, "Page header background
  dim").

## Workflow follow-up

- Agree the field name `image_dim` with remote-core and the Web Configurator before merging.
- Archive the change after review and merge.
