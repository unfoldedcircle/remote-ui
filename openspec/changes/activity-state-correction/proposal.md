# Manual activity state correction

## Why
An activity can remain ON after a device is switched off externally. The existing state correction is available inside the activity screen or the failed-activity menu, but not in the normal tile context menu.

## What changes
- Offer state correction for activity tiles in the existing context menu irrespective of ON/OFF.
- Show activity name, recorded state, a no-command warning, ON/OFF choices and cancellation.
- Preserve short taps and existing edit actions; reject running/unavailable entities and respect restricted profiles.
- Use the existing Core-API `set_entity_state` request and response/error handling.

## Capabilities
Modified: activities. Remote Two and Remote 3; tested against UI v0.88.0 and Core supporting the existing API. No new dependency.
