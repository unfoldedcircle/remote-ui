# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-31
- Reviewer: not reviewed yet (drafted with Claude Code)
- Change: video-stream-entity

## In-Force ADR Context Reviewed

- adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the definition and the state stay the core's
- adr/0007-one-input-idiom-per-screen.md - the screen only uses its `ButtonNavigation`
- adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - options, secrets and commands are in C++
- adr/0017-the-latest-request-wins-late-answers-are-dropped.md - applies to the address on demand
- adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - unknown options have their defaults
- adr/0022 and adr/0023 (proposed) - the same pattern for a second library and entity type

## Repository-Level ADRs Created

- adr/0024-video-player-from-a-firmware-library-loaded-at-runtime.md (Proposed) - ADR 0022 asks for a decision for
  every further library loaded at runtime
