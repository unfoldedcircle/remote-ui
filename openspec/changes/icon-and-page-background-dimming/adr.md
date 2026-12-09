# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-09
- Reviewer: Markus Zehnder (drafted with Claude Code)
- Change: icon-and-page-background-dimming

## In-Force ADR Context Reviewed

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - `image_dim` is stored by the
  core and set in the Web Configurator; the UI only renders it.
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - Both models.
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - The normalisation of `image_dim` and the
  page model role get unit tests (design.md D4).
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - Clamping and the default live in
  C++; QML binds the result and the per-state icon opacity.
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - A missing or invalid
  `image_dim` gives today's 70 %.
- adr/0021-the-design-system-owns-colours-type-and-selection-the-user-sets-the-fill-strength.md
  (supersedes 0019) - The scrim stays black; only its strength is user-set, as with the UI page
  backgrounds.

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.
