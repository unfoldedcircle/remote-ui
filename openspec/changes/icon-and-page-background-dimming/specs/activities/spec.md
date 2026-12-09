## ADDED Requirements

### Requirement: Activity tile icon
The icon of an activity tile SHALL be shown at full opacity in every state except Unavailable, and at 40 % opacity while the activity is Unavailable. A tile of an activity that is not enabled SHALL show the ban icon as every entity tile does (`entity-detail-controls`).

#### Scenario: Activity off
- **WHEN** an activity tile is shown for an activity in state Off
- **THEN** its icon is shown at full opacity

#### Scenario: Activity failed
- **WHEN** an activity tile is shown for an activity in state Error or Timeout
- **THEN** its icon is shown at full opacity

#### Scenario: Activity unavailable
- **WHEN** an activity tile is shown for an activity in state Unavailable
- **THEN** its icon is shown at 40 % opacity
