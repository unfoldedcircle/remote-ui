## MODIFIED Requirements

### Requirement: Short press, repeat, long press and release semantics
For each key a button-navigation configuration MAY declare `pressed`, `pressed_repeat`, `released` and `long_press` handlers. Without `long_press`, `pressed` SHALL run on the first press and on every auto-repeat press (or `pressed_repeat` instead, when declared); on an entity's control screen and on the activity bar, `pressed` without `pressed_repeat` SHALL run again on an auto-repeat of VOLUME_UP/DOWN, DPAD_UP/DOWN/LEFT/RIGHT and CHANNEL_UP/DOWN only; `released` SHALL run on release. With `long_press`, the press SHALL start an 800 ms timer; if the key is released before the timer fires, `pressed` SHALL run at the release; if the timer fires, `long_press` SHALL run once and `pressed` SHALL NOT run; auto-repeat presses SHALL be ignored while the key is held; `released` SHALL run on release in both cases.

#### Scenario: Short press with a long-press handler
- **WHEN** a key with a `long_press` handler is pressed and released after 300 ms
- **THEN** the `pressed` handler runs at the release and `long_press` does not run

#### Scenario: Long press
- **WHEN** a key with a `long_press` handler is held for 800 ms
- **THEN** `long_press` runs exactly once, `pressed` never runs, and the release runs only `released`

#### Scenario: Held key without a long-press handler
- **WHEN** DPAD_DOWN is held on a page that declares `pressed` and `pressed_repeat`
- **THEN** `pressed` runs once and `pressed_repeat` runs for every auto-repeat press until the release

#### Scenario: Held key on a control screen
- **WHEN** DPAD_MIDDLE or POWER is held on the control screen of a switch
- **THEN** the switch is toggled once
