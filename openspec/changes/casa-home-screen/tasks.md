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

- [x] 1.1 Add the UI setting "Home clock" to Display & Brightness, off by default, stored on the
      remote beside the fill strength. One `Q_PROPERTY` on the UI controller for QML to read.
      Done: `ui/homeClock` in `config.{h,cpp}` beside `ui/selectionFillLevel`, default false, and the
      "Home clock" row at the foot of Display & Brightness with the keypad chain
      `selectionFillSlider` <-> `homeClockSwitch`. Note for the device check: the desktop simulator
      only persists it with `UC_CONFIG_HOME` set, because `scripts/env/macos.sh` does not set it and
      the config path is then `/config.ini`.
- [x] 1.2 Give the page model "is the first page by position" in C++ (`src/ui/page/pages.{h,cpp}`),
      recomputed when the pages are loaded or reordered, exposed as a role. Not "the page whose id
      was first at load" (D4). Done as `Pages::firstPageId`, one property with one signal rather than
      a per-row role, so a reorder cannot leave the page that lost the position behind; recomputed in
      `append`, `clear`, `removeRows` and `swapData`. Four unit tests in `test_models.cpp`, including
      a move behind the first page that must emit nothing.
- [x] 1.3 Draw the clock in the page header (`src/qml/components/Page.qml`, the `header` component):
      `ui.time` formatted by `Config.clock24h`, the size from 0.1, centred in the header's upper
      part, above the dimming gradient, visible only when the setting is on, the page is first and
      reorder mode is off, and only once `ui.time` has a value (F2). New strings through `qsTr`.
      Done: the clock stands where that page's own name is drawn (`titleText` steps aside), so it
      costs no layout of its own; the text comes from `ui.largeClockText`, which is
      `homeScreen::largeClockText` and is empty until the time is known. The two new strings are in
      `resources/translations/en_US.ts` (ADR 0006).
- [x] 1.4 Hide the status bar's clock while the large one is visible: add the condition to the
      existing swap in `src/qml/components/StatusBar.qml:36-70` rather than a second rule (D6).
      Done: one `syncClock()` decides it for both kinds of page from `scrolledIntoContent` and
      `largeClock`, so the home page is the ordinary page inverted and there is no second rule. The
      300 ms opacity animation is the one that was already there.
- [x] 1.5 Cap the home page's header at 440 px and keep the card at `MediaComponent`'s horizontal
      180 px form (D5): the rule goes in `reCalculateHeaderHeight()`'s C++ input, not as a magic
      number in QML (ADR 0012). Done as `homeScreen::headerHeight`, reached from QML through
      `ui.pageHeaderHeight(...)`; the card is kept compact by `mediaComponentHeight` and
      `isComponentHorizontal: page.isHomePage`, which is the form `MediaComponent` draws by itself
      below 260 px. Seven unit tests cover every combination.
- [x] 1.6 Hide the clock for the length of reorder mode, as the activity bar already is (F9).
- [x] 1.7 Unit tests in `test/ui/` for 1.2 and 1.5; register them in `test/CMakeLists.txt`.
      Done: `test_home_screen.cpp` (23 cases, new target `testHomeScreen`) and four cases in
      `test_models.cpp`. Both green; `testUiModels` reports 32 passed, 0 failed, so nothing
      regressed. `make test` needs CMake, which is not installed on this machine, so the two targets
      were compiled and run directly against the Qt in `/opt/homebrew/opt/qt@5`.
- [x] 1.8 `docs/key-navigation.md`: the home page adds no key, and say so — the header's card keeps
      left and right while it has the input, the list keeps the page swipe (D7, ADR 0007).
- [x] 1.9 Register the new files and the setting in `remote-ui.pro` and the `.qrc`, run `./cpplint.sh`
      clean, and add the `CHANGELOG.md` entry. Done: `src/ui/homeScreen.h` in `remote-ui.pro`; no
      `.qrc` entry, because the clock lives in `Page.qml` and no QML file was added. cpplint is clean
      on every changed and new C++ file, and `make macos` builds (0.88.0-4-g8e7cd06).
- [ ] 1.10 Device check on a Remote 3 and a Remote Two (ADR 0008): the clock over a bright and a dark
      background image, the 500 ms header animation with a finger on the panel, and the keypad path.
      Open: not done, and not doable from here - it needs the two remotes. The desktop simulator
      against the core simulator is the furthest this machine reaches.

## 2. The room page (`feat/casa-room-page`)

- [x] 2.1 Add the open mode store: `inline` / `page` per group id, default `inline`, kept on the
      remote, pruned when groups load so a deleted group's mode goes with it (D2, F7). C++, with a
      unit test for default, set, kept and pruned.
      Done: `src/ui/groupOpenMode.h` holds the rules as free functions over a QStringList of the ids
      that open as a page, so the default stores nothing and the rules test without a QSettings;
      `Config` wraps them at `ui/groupsOpeningAsPage` beside the other UI-only settings. Pruning is
      driven by a new `GroupController::groupsLoaded` signal, emitted after a load and after a
      deletion, which the UI controller connects to `Config::pruneGroupOpenModes` - the group
      controller has no Config and did not acquire one. 8 unit tests, all green.
- [~] 2.2 Add "Open as a page" / "Open in the list" to the group edit menu
      (`src/qml/components/group/*`), with the restricted-profile behaviour unchanged. Strings
      through `qsTr`.
      Written: the entry is first in the group's edit menu and reads "Open in the list" once the mode
      is `page`. NOT exercised - see 2.4.
- [~] 2.3 Branch the group tile's tap and its DPAD_MIDDLE on the open mode: `inline` as today,
      `page` loads the room page. An empty group opens neither (F6).
      Written: `Config.groupOpensAsPage(groupId) && groups.count > 0` in the tile's onClicked, so an
      empty group still opens neither. NOT exercised - see 2.4.
- [~] 2.4 Add the room page as a screen over the main screen, loaded the way an entity screen is: a
      title bar with the group's name and a close control, and the group's entity rows at 140 px,
      10 px apart, in the group's order (D3). Reuse the open group tile's row component — do not
      write a second entity row.
      Written as `components/group/RoomPage.qml`, registered in main.qrc, modelled on PageSelector's
      open/close scaffolding: a title bar with the group's name and a close, the group's rows through
      the same `entities/Base.qml` the open tile uses, and three ways out - BACK, the close control,
      and pulling the list past its top, which plays the same haptic bump the main screen's pull-down
      plays. Builds, design-check clean at 184 files, no QML errors at startup.
      NOT EXERCISED: the core simulator has no groups at all (`get_groups` answers with none), so
      nothing on screen opens this page yet. It needs a group made in the web configurator, or by
      hand on the simulator - "Add group" is behind a HOME long press, and a synthetic key press does
      not hold long enough to trigger one.
- [ ] 2.5 One input idiom on the room page (ADR 0007): up and down walk the rows and stop at the
      ends, DPAD_MIDDLE runs the row's quick action, a long press opens the entity screen, BACK and
      the close control return with the group tile selected and the main page's scroll position
      intact.
- [ ] 2.6 Close the room page when the core empties or deletes its group, with no error (F5).
      Unit-test the model side of both.
- [x] 2.7 Unit tests in `test/ui/` for 2.1 and 2.6; register them in `test/CMakeLists.txt`.
      Done: 8 cases in `test_group_open_mode.cpp` for the store's rules, and two in
      `test_group_controller.cpp` for the signal the pruning hangs off - that it names what is LEFT
      after a deletion, and that deleting the last group still sends an empty list rather than no
      signal at all. testGroupController is 10 passed, 0 failed.
- [x] 2.8 `docs/key-navigation.md`: the room page's idiom.
      Done: the room page's idiom, and why a touch user has two ways out the keypad does not need.
- [x] 2.9 Register the new files in `remote-ui.pro` and the `.qrc`, run `./cpplint.sh` clean, and add
      the `CHANGELOG.md` entry.
      Done: `RoomPage.qml` in `main.qrc`, `groupOpenMode.h` in `remote-ui.pro`, the test target in
      `test/ui/CMakeLists.txt`. cpplint clean, design-check clean at 184 files, CHANGELOG entry
      added.
- [ ] 2.10 Device check on both models: the rows at both panel heights, a group of one entity, a group
      of ten, and the keypad path in and out.

## 3. Verification against a core (both phases)

- [ ] 3.1 Configure `uc-core-simulator` with two groups, one in each open mode, and two media
      players, and walk the verification target of design.md section "Verification Target", item 2.
      Record what was seen, not that it was run.
