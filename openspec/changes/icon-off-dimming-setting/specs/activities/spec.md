## MODIFIED Requirements

### Requirement: Activity tile icon
The icon of an activity tile SHALL be shown at 40 % opacity while the activity is Unavailable. While the "Dim icons when off" setting is on (`settings-menu`), it SHALL also be shown at 40 % while the activity is Off, and at full opacity in every other state, e.g. On, Running, Error, Timeout or Completed; while the setting is off, at full opacity in every state except Unavailable. A tile of an activity that is not enabled SHALL show the ban icon as every entity tile does (`entity-detail-controls`).

#### Scenario: Activity off
- **WHEN** an activity tile is shown for an activity in state Off and the setting is on
- **THEN** its icon is shown at 40 % opacity

#### Scenario: Activity off without dimming
- **WHEN** an activity tile is shown for an activity in state Off and the setting is off
- **THEN** its icon is shown at full opacity

#### Scenario: Activity failed
- **WHEN** an activity tile is shown for an activity in state Error or Timeout and the setting is on
- **THEN** its icon is shown at full opacity

#### Scenario: Activity unavailable
- **WHEN** an activity tile is shown for an activity in state Unavailable
- **THEN** its icon is shown at 40 % opacity
