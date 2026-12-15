# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-15
- Reviewer: not reviewed yet (drafted with Claude Code)
- Change: ip-settings

## In-Force ADR Context Reviewed

- adr/0002-qt-5-15-lts-pinned.md - The numeric keypad is a Qt Virtual Keyboard 5.15 layout; no
  Qt 6 API.
- adr/0004-gpl-3-license-and-published-source.md - No third-party code or asset is added.
- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - The core applies, verifies and
  rolls back; the UI checks the form, sends the request and shows the outcome. UI and core ship
  together, so there is no path for a core without the fields.
- adr/0006-en-us-ts-is-the-only-edited-translation.md - All texts are new `en_US.ts` entries with
  translator comments.
- adr/0007-one-input-idiom-per-screen.md - The pages use the focus chain of the setting screens.
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - Both models; only the position of the
  entry row differs, because the band row is Remote 3 only.
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - Validation, form difference, state machine
  and parsing are unit tested.
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - Form state and rules are C++
  (design D3).
- adr/0017-the-latest-request-wins-late-answers-are-dropped.md - One change at a time: the form is
  disabled while a request is unanswered or a change is pending.
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - Unknown modes, states and error
  names have a fallback (design D4).
- adr/0020-two-selection-styles-fill-in-menu-lists-ring-on-setting-screens.md - The pages are
  setting screens: ring on the control.
- adr/0021-the-design-system-owns-colours-type-and-selection-the-user-sets-the-fill-strength.md -
  Existing text roles and colours only (design D12).

## Repository-Level ADRs Created

- adr/0024-ip-settings-are-saved-as-a-form-and-follow-the-outcome-the-core-reports.md - The IP
  settings are the exception to "a setting applies when it is changed": they are saved with
  "Save", and a change of the address is finished by the outcome the core reports.

## Notes

- ADR 0024 is Proposed and is decided with the review of this change.
