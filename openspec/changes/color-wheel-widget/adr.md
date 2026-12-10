# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-10
- Reviewer: not reviewed yet (drafted with Claude Code)
- Change: color-wheel-widget

## In-Force ADR Context Reviewed

- adr/0002-qt-5-15-lts-pinned.md - `QQuickPaintedItem`, `QConicalGradient` and `QRadialGradient`
  are Qt 5.15 Gui / Quick; no new Qt module (design D3).
- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - The core stores the item and
  owns the light state; the UI shows a picked colour for at most 3 s and then the reported one.
- adr/0006-en-us-ts-is-the-only-edited-translation.md - One new text with a translator comment.
- adr/0007-one-input-idiom-per-screen.md - The activity page keeps its button-mapping idiom; the
  widget adds no key handling.
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - Both models.
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - Defaults, support, geometry, command and
  the drawn disc are unit tested.
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - The geometry and the defaults
  are C++ (design D1); the widget keeps the optimistic colour of its presentation.
- adr/0016-the-ui-touches-as-little-hardware-as-possible.md - The haptic click through the
  existing `Haptic` API only.
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - Unknown `label_position`,
  `update_mode` and `show_name` values fall back (design D8).
- adr/0019-the-design-system-owns-colours-type-and-selection.md - Label role, mark and opacities
  are existing tokens; the wheel's colours are the light's, not design colours. The knob ring
  tokens are an open question in design.md.

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.
