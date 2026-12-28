# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-24
- Reviewer: Markus Zehnder (drafted with Claude Code)
- Change: held-keys-by-receiver
- Extended on 2026-12-28 by "Repeats by the command" (tasks.md 4), which adds no ADR

## In-Force ADR Context Reviewed

Relevant to this change:

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the UI sends the user's intent
  (a tap, a hold and its end); the core and the driver decide what it does
- adr/0007-one-input-idiom-per-screen.md - every screen keeps its idiom; only what a held button
  sends changes
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - no hardware involved
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - the rule is covered in `testRemoteEntity` and
  `testMediaPlayerEntity`, the activity bar and the control screens in `testScreenStack`
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - the rule is in the C++ entities; the
  QML forwards the button events

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.

## Notes

The key-hold model itself is recorded as an ADR by the native key repeat change (#69).
Stacked on `ir-button-tap-and-hold`, `touch-button-hold`, `remote-button-press-and-hold` and
`media-player-press-and-hold`: archive it after them.
