## ADDED Requirements

### Requirement: Manual activity correction from the tile menu
A non-restricted activity tile context menu SHALL offer state correction. The correction popup SHALL display the activity name, recorded state, a no-command warning, ON and OFF actions and Cancel. It SHALL use only the existing state correction request. A running or unavailable activity cannot be corrected.

#### Scenario: Mark an active activity off
- **WHEN** an ON activity tile is held and OFF is selected in the correction menu
- **THEN** only a state correction request targeting that activity with OFF is sent

#### Scenario: Mark an inactive activity on
- **WHEN** an OFF activity tile is held and ON is selected
- **THEN** only a state correction request targeting that activity with ON is sent

#### Scenario: Cancel
- **WHEN** the correction popup is cancelled
- **THEN** no command or correction is sent

#### Scenario: Short tap
- **WHEN** an activity tile is tapped briefly
- **THEN** its original tap behavior remains unchanged

#### Scenario: Duplicate correction
- **WHEN** a correction is selected repeatedly before the first request settles
- **THEN** no second correction request for the same activity is sent

#### Scenario: Activity becomes unavailable or running
- **WHEN** a selected activity becomes unavailable or running before confirmation
- **THEN** no correction is sent and the user is notified
