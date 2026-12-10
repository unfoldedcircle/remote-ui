## Why

The icon-and-page-background-dimming change stopped dimming the icon of an activity that is
off, because an activity is off most of the time it is seen. Users who liked to see at a glance
which activity runs lost that, and the other entity types still dim their icons while off. The
choice belongs to the user, for all entity types alike.

## What Changes

- Settings > User interface gets a "Dim icons when off" switch, on by default. The UI stores it
  on the remote; it is not sent to the core.
- While it is on, a tile icon on the main screen is dimmed to 40 % while its entity is off,
  as before the icon-and-page-background-dimming change; an activity is dimmed only while Off,
  and lit while On, Running, Error, Timeout or Completed.
- While it is off, a tile icon is dimmed only while the entity is Unavailable, for every entity
  type.
- An unavailable entity's icon is dimmed in both cases.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `settings-menu`: the new switch on the User interface page, stored by the UI.
- `activities`: the activity tile icon follows the setting.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API: none; the setting is local.
- Code: `Config` (`ui/dimOffIcons`), `Ui.qml` (switch), `entities/Base.qml` (tile icon).
- Specs: builds on the `activities` requirement "Activity tile icon" of the change
  icon-and-page-background-dimming, which must be archived first.
- Tests: none; see design.md D3.
- Docs: `CHANGELOG.md`.
- Third-party code and assets: none.
