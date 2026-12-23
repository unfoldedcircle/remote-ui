# Design

## Current State Analysis
Baseline commit 5340e1a736bb28e00fe5d4ef4ebccb68fc29753e (v0.88.0).
- MainContainer.qml:144, three edit actions (rename/icon/remove) for all entity tiles.
- Base.qml:456, one hold handler on the body; the icon at :483 has a separate tap handler.
- Base.qml:115 and Activity.qml:955, two existing correction menus with ON/OFF callbacks.
- entityController.cpp:341, one shared setEntityState function with authoritative response and error notifications.
- PopupMenu.qml:37, existing native menu and d-pad ownership; single-line header.

## Design
Add an activity-only entry to openEntityEditMenu. Reuse PopupMenu with optional detail text and existing localized Activity strings. The existing state correction controller remains the only API path. Lookup the entity again at selection and reject running/unavailable entities as the existing activity screen does. A pending request map prevents concurrent corrections for one entity; resolve on the response or disconnect. Use the existing footer cancel and button navigation. Add the same hold handler for the activity icon, keeping other entity input unchanged.

## Risks / trade-offs
- A long press also triggers a tap → handle as a QML MouseArea pressAndHold, preserve existing tap handlers and verify with real touch.
- State changed or entity removed during menu → resolve by ID, recheck on confirmation; don't send a sequence.
- Repeat tap during exit animation → accept only first selected popup action and guard pending state request.
- Timeout/disconnect → use existing Core API timeout and error handling, drop stale responses after disconnect.
- Other activity state changes → no local optimistic changes; state belongs to Core.
- Existing ON correction can open the activity screen by the normal external state event; no explicit navigation or sequence in new menu.
- Resource impact: no polling, threads, animation or new module; only bounded pending entries for user requests and optional native text.
- Hardware/simulator verification: test touch and d-pad on UCR3; validate UCR2 parity, groups, standby, web configurator and failure cases.

## Migration
No settings or configuration migration. Test against the matching 2.14.0 firmware; install a custom UI only after explicit user agreement to the manufacturer's permanent acknowledgement. Test workflow is fork-only and excluded from upstream PR.
