# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-21
- Reviewer: Markus Zehnder (drafted with Claude Code)
- Change: remote-button-press-and-hold

## In-Force ADR Context Reviewed

Relevant to this change:

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the UI sends the user's intent
  (a tap or a hold); which remote gets `press` and the stop is the core's decision, so the UI sends
  both on every screen. UI and core ship together
- adr/0007-one-input-idiom-per-screen.md - both screens keep their `ButtonNavigation` idiom; only
  what the remote entity sends changes
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - no hardware involved
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - the rule is covered in `testRemoteEntity`
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - the rule stays in the C++ remote
  entity; the QML loses a parameter
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - `press_and_hold` becomes a feature the
  UI knows; other unknown features are still ignored

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.

## Notes

This is the second tactical step after `ir-button-tap-and-hold`. The key-hold model itself is
recorded as an ADR by the native key repeat change (#69).
