# ADR Review Manifest

## ADR Review Completed

- Date: 2026-12-15
- Reviewer: Markus Zehnder (pending review of this change)
- Change: media-position-timestamp

## In-Force ADR Context Reviewed

ADRs 0001–0023 in `docs/adr/` were listed; the ones relevant to this change:

- docs/adr/0005-core-api-over-websocket-ui-holds-no-business-logic.md - the position and its
  timestamp stay the core's; the UI only derives what to draw between two reports. The clock of
  the timestamp is the core's part (maintainer decision, 2026-12-15); the UI compares it with the
  remote's clock only.
- docs/adr/0018-the-ui-tolerates-core-api-values-it-does-not-know.md - a malformed timestamp is
  ignored and logged, never an error.
- docs/adr/0017-the-latest-request-wins-late-answers-are-dropped.md - loaded entities and live
  events reach the entity through one path and are treated alike.
- docs/adr/0012-qml-is-presentation-only-logic-and-models-in-cpp.md - the computation is in C++;
  no QML changes.
- docs/adr/0009-unit-tests-for-new-logic-and-bug-fixes.md - the reason the logic is a unit of its
  own with injected clocks.
- docs/adr/0016-the-ui-touches-as-little-hardware-as-possible.md - `CLOCK_BOOTTIME` is a kernel
  clock, not a hardware backend; the desktop falls back to `QElapsedTimer`.
- docs/adr/0008-remote-two-and-remote-3-with-feature-parity.md - no model branch.
- docs/adr/0002-qt-5-15-lts-pinned.md, docs/adr/0003-static-aarch64-binary-from-the-public-toolchain.md -
  Qt 5.15 APIs only; two new source files registered in `remote-ui.pro`.

## Repository-Level ADRs Created

- None: no major durable architectural decisions were introduced by this change.

## Notes

The decision that the core owns the clock of the timestamp is recorded with the remote-core
change; in this repository it follows from ADR 0005 and needs no ADR of its own.
