# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-10
- Reviewer: not reviewed yet (drafted with Claude Code)
- Change: toggle-widget

## In-Force ADR Context Reviewed

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - The core stores the item and
  owns the entity state; the UI shows an optimistic state for at most 3 s and then the reported
  one.
- adr/0006-en-us-ts-is-the-only-edited-translation.md - One new text with a translator comment.
- adr/0007-one-input-idiom-per-screen.md - The activity page and the remote page keep their
  button-mapping idiom; the widget adds no key handling.
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - Both models.
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - The feature table and the command choice
  are unit tested.
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - The feature table is C++
  (design D1); the widget keeps the optimistic state of its presentation.
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - Unknown `label_position` and
  feature values fall back (design D7); a remote page accepts an item without a `toggle` object
  (design D8).
- adr/0019-the-design-system-owns-colours-type-and-selection.md - The switch of the setting
  screens and the unavailable tokens are reused; no new colour.

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.
