# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-21
- Reviewer: Markus Zehnder (drafted with Claude Code)
- Change: media-player-press-and-hold

## In-Force ADR Context Reviewed

Relevant to this change:

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the UI sends the user's intent
  (a tap or a hold). It gates on the entity feature the core announces, because a core before this
  change forwards media-player params untouched
- adr/0007-one-input-idiom-per-screen.md - the activity screen keeps its `ButtonNavigation` idiom;
  only what the media-player entity sends changes
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - no hardware involved
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - the rule is covered in
  `testMediaPlayerEntity`
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - the rule is in the C++
  media-player entity; the QML forwards the button events
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - `press_and_hold` becomes a
  feature of the media player the UI knows

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.

## Notes

The key-hold model itself is recorded as an ADR by the native key repeat change (#69).
