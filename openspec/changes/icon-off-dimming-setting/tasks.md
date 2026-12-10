## 1. Setting

- [x] 1.1 `Config`: `dimOffIcons` property, stored as `ui/dimOffIcons`, default `true`.
- [x] 1.2 `Ui.qml`: "Dim icons when off" switch after "Shrink paused artwork", with keypad
      navigation.

## 2. Tile icon

- [x] 2.1 `Base.qml`: `iconLit()`; every entity type passes its active and Unavailable states;
      an activity is active in every state but Off.

## 3. Docs

- [x] 3.1 `CHANGELOG.md`, "Unreleased", "Added"; `resources/translations/en_US.ts`.

## 4. Verification

- [ ] 4.1 Simulator: default dims an activity that is off and a light that is off; switch off
      lights both; an unavailable entity stays dimmed; the value is kept after a restart;
      keypad reaches the switch.
- [x] 4.2 `./design-check.sh`, `./cpplint.sh`, build.
