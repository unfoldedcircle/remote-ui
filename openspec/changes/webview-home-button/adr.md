# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-14
- Reviewer: Markus Zehnder (drafted with Claude Code)
- Change: webview-home-button

## In-Force ADR Context Reviewed

ADRs 0001–0018, 0020 and 0021 are accepted and in force. 0019 is superseded by 0021; 0022 and 0023 are proposed and
not in force. Relevant to this change:

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the core stores the button mapping and refuses
  `pass` for HOME; UI and core ship together, so the UI needs no fallback for a core without HOME
- adr/0007-one-input-idiom-per-screen.md - HOME stays on the screen's `ButtonNavigation`, and its long press uses
  `ButtonNavigation`'s own `long_press`, not a second mechanism
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - HOME is a common button of both models
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - the rule and the screen behaviour are unit tested in the
  existing web view targets
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - the buttons, defaults and the `pass` rule are in
  `entity::WebviewButtons` (C++); QML keeps the key map of the screen, as before
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - `pass` for HOME is dropped like an invalid action
- adr/0023-the-ui-executes-the-commands-the-core-routes-to-it.md (proposed) - unchanged

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.

## Notes

The fixed long press of HOME is a rule of the `webview-entity` capability ("HOME in the fullscreen web view") and of the
Core-API (`WebviewButton`), not an architecture decision.
