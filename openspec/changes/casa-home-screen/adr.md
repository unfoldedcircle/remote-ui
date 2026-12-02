# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-02
- Reviewer: pending (drafted with Claude Code on the `casa` fork, not yet reviewed)
- Change: casa-home-screen

## In-Force ADR Context Reviewed

ADRs 0001–0023 were reviewed; ADR 0019 is superseded by ADR 0021, all others are in force. These are
relevant to this change:

- adr/0002-qt-5-15-lts-pinned.md - Qt 5.15 API only. The clock is a `Text`, the room page a
  `ListView` over the main screen, and the carousel is the `ListView` already in the header. Nothing
  here reaches for a Qt 6 type or a private API.
- adr/0003-static-aarch64-binary-from-the-public-toolchain.md - No library is added and no asset is
  added: the landscape is the page's own background image. Q-2 of design.md exists because shipping a
  set of time-of-day scenes WOULD push against this ADR, which is why it is a question and not a
  decision.
- adr/0004-gpl-3-license-and-published-source.md - Own code only, GPL-3.0 like the rest; no third
  party source enters, so the About screen's licences are unchanged.
- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - The decisive one. A room is a
  group the core already serves (D1), the activity bar's contents are computed from the model the
  core feeds (`pageActivities`), and no new message is sent. The one piece of state the UI keeps is
  the open mode (D2), a display preference, with ADR 0021's fill strength as precedent; D2 names the
  alternative of putting it in the core and Q-3 keeps that road open.
- adr/0007-one-input-idiom-per-screen.md - The home page keeps the main screen's idiom: up and down
  walk the tiles, left and right swipe the page, and the header's card takes left and right while it
  has the input exactly as the activity bar does today. D7 records that the rejected first design
  would have added a third meaning for left and right. The room page has one idiom of its own: the
  rows, with BACK out.
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - The same feature on both models. Nothing
  is gated on the panel: 480 x 800 and 480 x 854 differ only in how many room rows are on screen, and
  the verification target names both.
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - The new logic is the header height rule, the
  open mode store and "first page by position"; all three are tested, and tasks.md registers the test
  targets.
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - The header height rule and the open
  mode store go in C++ (`page.cpp` / the UI controller and the UI's own settings), not in QML. QML
  reads a property and draws. The clock's text is already `ui.time` formatted by `Config.clock24h`,
  which is the existing split.
- adr/0013-logging-through-qt-categories-to-journald.md - One category for the new screen; the open
  mode store logs a pruned group at debug level only.
- adr/0015-start-up-shows-feedback-first-then-connects.md - The clock must not hold the first frame
  and must not draw zeroes before the system clock is read: F2 of the Failure Mode Analysis and the
  "No time yet" scenario.
- adr/0016-the-ui-touches-as-little-hardware-as-possible.md - The clock reads `ui.time`, the one time
  source the status bar already reads. No new hardware or system call.
- adr/0017-the-latest-request-wins-late-answers-are-dropped.md - No new request, so nothing new to
  drop; the groups the room page shows are the ones the existing `get_groups` handling already
  resolves against the current profile.
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - A group with no entities, a group
  deleted under an open room page, and a player that leaves the activity bar are all specified
  (F4-F6) rather than left to crash.
- adr/0020-two-selection-styles-fill-in-menu-lists-ring-on-setting-screens.md - The home page's tiles
  and the room page's rows are menu-like lists, so they take the fill, which is what they take today.
  The room page introduces no new selection style.
- adr/0021-the-design-system-owns-colours-type-and-selection-the-user-sets-the-fill-strength.md - The
  selection colour is the user's five-step level, not the #595959 of the drawings (D8), and the clock
  size is the design system's to decide, not this change's (Q-1).
- adr/0023-the-ui-executes-the-commands-the-core-routes-to-it.md - Unaffected: the room page's rows
  send the same entity commands the group rows send.

## Not Relevant

0001 (openspec adoption), 0006 (en-US translation source — the new strings go through `qsTr` into
`en-US.ts` as usual), 0010 (icon font), 0011 (qmake/CMake split — tasks.md registers the files in
both), 0014 (media artwork cache — the card uses the artwork the cache already holds), 0022 (web
engine library).

## Notes

No ADR is contradicted by this change and no new ADR is proposed. The one place where a new ADR
could become necessary is Q-3: if the open mode moves into the Core-API, the decision of who owns a
group's display preference is worth recording.
