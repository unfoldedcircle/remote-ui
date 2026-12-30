# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-30
- Reviewer: drafted with Claude Code, for review by the maintainer
- Change: sound-settings

## In-Force ADR Context Reviewed

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the core owns the settings, the UI applies what it
  reports
- adr/0006-en-us-ts-is-the-only-edited-translation.md - four new strings in `en_US.ts` only
- adr/0007-one-input-idiom-per-screen.md - both pages stay on the QML focus chain
- adr/0008-remote-two-and-remote-3-with-feature-parity.md - no difference between the models
- adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - see tasks.md
- adr/0017-the-latest-request-wins-late-answers-are-dropped.md - `background_playback` uses the request handling of the
  other web view settings
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - an unknown `background_playback` counts as `pause`
- adr/0022-web-engine-from-a-firmware-library-loaded-at-runtime.md (proposed) - two more optional functions

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.
