# ADR 0024 — IP settings are saved as a form and follow the outcome the core reports

|                |                                                                                           |
| -------------- | ----------------------------------------------------------------------------------------- |
| **Status**     | Proposed                                                                                  |
| **Supersedes** | — (none)                                                                                  |
| **Date**       | 2026-12-15                                                                                |
| **Deciders**   | Markus Zehnder                                                                            |
| **Related**    | ADR 0005, ADR 0017, `openspec/changes/ip-settings`, `openspec/specs/settings-menu`        |

## Context

Every setting of the remote is sent to the core when its switch or slider changes; there is no "Save", and a refused
value is a warning notification (`settings-menu`, "Immediate application of settings"). The IP settings of the WiFi
interface do not fit this rule:

- A static configuration is valid only as a whole: an address without its subnet mask, gateway and DNS server cannot
  be applied, so the values cannot be sent one by one.
- The core answers a change of the address before it applies it. It then verifies the new configuration and rolls it
  back when the gateway does not answer. The answer to the request is therefore not the result.
- A wrong value can make the remote unreachable for integrations, docks and the web configurator.

## Decision

- The IP settings pages are forms: the values are edited locally, checked at the field, and sent with "Save". "Cancel"
  and BACK discard them. A switch on these pages is part of the form and is not sent when it changes.
- A change the core answers with "accepted" is not finished by that answer. The UI waits for the outcome the core
  reports with a configuration change, shows that it waits, and then shows the outcome: the new address, or why the
  previous settings are active again.
- The UI never repeats or reverts a change on its own. Applying without the core's check is offered only after the
  core refused or rolled back a change, and only behind a confirmation that states the consequence.
- The rule "a setting applies when it is changed" stays in force for every other settings page. Another form needs its
  own decision.

## Consequences

- **Easier:** a half-entered configuration never reaches the core; the user sees one result for one change; the UI
  holds no logic for verification or rollback (ADR 0005).
- **Harder:** the settings have two interaction models, and a user can leave a form without saving. The pages need a
  visible "Save" state and the wait needs an end when the core's report is lost.
- **Follow-up:** `settings-menu` names the exception; the design system gets the persistent field error and the form
  buttons of these pages.
