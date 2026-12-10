## Context

`EntityController::loadAllEntities()` requests the configured entities page by page; the failure
callback logs the error and emits `allEntitiesLoaded()`. The core API client gives every request
10 s (`UC_UI_REQUEST_TIMEOUT`) and drops an answer that arrives later. A core that was just
started is busy with its integrations and can take longer for a page. The resume window after a
wakeup already sends failed entity commands again, but only for failures that are not a rejection
(`isRequestRejected()` in `commandRetryPolicy`).

## Goals / Non-Goals

**Goals:** load all entities when the core answers a page late; keep the load bounded.

**Non-Goals:** a longer request timeout; retrying other requests; handling an answer that arrives
after its timeout.

## Decisions

### D1: Request the failed page again, up to 3 times, 2 s apart

The same page is requested again with the same load generation and the set of entities loaded so
far, so a reconnect or a new load still invalidates it. After 3 repetitions the load ends as
before: no entity is removed and the profile is loaded. A rejection (`isRequestRejected()`) fails
the same way again and ends the load at once.

Alternative: a longer timeout for `get_entities`. Rejected: it delays the profile on every start
and would still fail on a slower core.

### D2: The decision is a function of the retry policy

`mayRetryEntityPage(code, retries)` sits beside `isRequestRejected()` in `commandRetryPolicy` and
is unit tested (ADR 0009). The loader itself needs a connected core and is not unit tested.

### D3: The placeholder entity has `commandInProgress`

`Base.qml` binds the busy spinner to `currentEntityObj.commandInProgress`; the placeholder used
until the entity is loaded lacks it, which logs a warning per tile and binding evaluation.

## Risks / Trade-offs

- [A core that never answers] → 3 more requests, 2 s apart, then the load ends as before
  (about 40 s instead of 10 s until the profile loads).
