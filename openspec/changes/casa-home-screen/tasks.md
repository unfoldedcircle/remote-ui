# Tasks

The decisions are D1-D8 and the questions Q-1 to Q-3 in design.md. Nothing here is implemented: every
task is open. The phases are file-disjoint and in dependency order — phase 1 can be built, reviewed
and lived with on its own, and phase 2 needs none of it.

Phase 0 is a decision, not code, and blocks phase 1's layout.

## 0. Settle the clock's type (Q-1)

- [x] 0.1 Measure "00:00" and "00:00 am" in Poppins Light at 90, 146 and 180 px against the 480 px
      panel, with the gutter of 20 px. Decide between a new Display step and `display(180)` with
      negative tracking, and write the answer into `docs/design-system.md` section 4 with its
      reason. Done when the design system names one size for a clock and this change uses it.
      Answered: `display(150)`, hours and minutes only, no meridiem at any size. Measured with
      Poppins Light (the firmware's face, not in the repository) against the 440 px inside the
      gutter: "00:00" 397 / 424 / 477 px at 150 / 160 / 180, and 441 px at 180 with -4 % tracking;
      "00:00 am" 416 px at 90 px and over the gutter from 110 px on, which is what rules a single
      size for both formats out. `docs/design-system.md` section 4 has the step and the reason;
      design.md Q-1 and the `casa-home` clock requirement are updated.

## 1. The home page and its clock (`feat/casa-home-clock`)

- [ ] 1.1 Add the UI setting "Home clock" to Display & Brightness, off by default, stored on the
      remote beside the fill strength. One `Q_PROPERTY` on the UI controller for QML to read.
      Verified: the switch survives a restart; with it off every page is pixel-identical to
      `68477a4` on the desktop simulator.
- [ ] 1.2 Give the page model "is the first page by position" in C++ (`src/ui/page/pages.{h,cpp}`),
      recomputed when the pages are loaded or reordered, exposed as a role. Not "the page whose id
      was first at load" (D4). Unit test: reorder the pages and assert the flag moves.
- [ ] 1.3 Draw the clock in the page header (`src/qml/components/Page.qml`, the `header` component):
      `ui.time` formatted by `Config.clock24h`, the size from 0.1, centred in the header's upper
      part, above the dimming gradient, visible only when the setting is on, the page is first and
      reorder mode is off, and only once `ui.time` has a value (F2). New strings through `qsTr`.
- [ ] 1.4 Hide the status bar's clock while the large one is visible: add the condition to the
      existing swap in `src/qml/components/StatusBar.qml:36-70` rather than a second rule (D6).
      Verified on the simulator: scroll down, the small clock and the page name appear and the large
      one goes; scroll up, the reverse; at 300 ms each way.
- [ ] 1.5 Cap the home page's header at 440 px and keep the card at `MediaComponent`'s horizontal
      180 px form (D5): the rule goes in `reCalculateHeaderHeight()`'s C++ input, not as a magic
      number in QML (ADR 0012). Unit test: the height chosen with no activity, with an activity, and
      with an activity that has a media image, for a home page and for an ordinary page.
- [ ] 1.6 Hide the clock for the length of reorder mode, as the activity bar already is (F9).
- [ ] 1.7 Unit tests in `test/ui/` for 1.2 and 1.5; register them in `test/CMakeLists.txt`.
- [ ] 1.8 `docs/key-navigation.md`: the home page adds no key, and say so — the header's card keeps
      left and right while it has the input, the list keeps the page swipe (D7, ADR 0007).
- [ ] 1.9 Register the new files and the setting in `remote-ui.pro` and the `.qrc`, run `./cpplint.sh`
      clean, and add the `CHANGELOG.md` entry.
- [ ] 1.10 Device check on a Remote 3 and a Remote Two (ADR 0008): the clock over a bright and a dark
      background image, the 500 ms header animation with a finger on the panel, and the keypad path.

## 2. The room page (`feat/casa-room-page`)

- [ ] 2.1 Add the open mode store: `inline` / `page` per group id, default `inline`, kept on the
      remote, pruned when groups load so a deleted group's mode goes with it (D2, F7). C++, with a
      unit test for default, set, kept and pruned.
- [ ] 2.2 Add "Open as a page" / "Open in the list" to the group edit menu
      (`src/qml/components/group/*`), with the restricted-profile behaviour unchanged. Strings
      through `qsTr`.
- [ ] 2.3 Branch the group tile's tap and its DPAD_MIDDLE on the open mode: `inline` as today,
      `page` loads the room page. An empty group opens neither (F6).
- [ ] 2.4 Add the room page as a screen over the main screen, loaded the way an entity screen is: a
      title bar with the group's name and a close control, and the group's entity rows at 140 px,
      10 px apart, in the group's order (D3). Reuse the open group tile's row component — do not
      write a second entity row.
- [ ] 2.5 One input idiom on the room page (ADR 0007): up and down walk the rows and stop at the
      ends, DPAD_MIDDLE runs the row's quick action, a long press opens the entity screen, BACK and
      the close control return with the group tile selected and the main page's scroll position
      intact.
- [ ] 2.6 Close the room page when the core empties or deletes its group, with no error (F5).
      Unit-test the model side of both.
- [ ] 2.7 Unit tests in `test/ui/` for 2.1 and 2.6; register them in `test/CMakeLists.txt`.
- [ ] 2.8 `docs/key-navigation.md`: the room page's idiom.
- [ ] 2.9 Register the new files in `remote-ui.pro` and the `.qrc`, run `./cpplint.sh` clean, and add
      the `CHANGELOG.md` entry.
- [ ] 2.10 Device check on both models: the rows at both panel heights, a group of one entity, a group
      of ten, and the keypad path in and out.

## 3. Verification against a core (both phases)

- [ ] 3.1 Configure `uc-core-simulator` with two groups, one in each open mode, and two media
      players, and walk the verification target of design.md section "Verification Target", item 2.
      Record what was seen, not that it was run.
