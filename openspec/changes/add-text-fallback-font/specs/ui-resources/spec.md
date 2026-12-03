## ADDED Requirements

### Requirement: Optional text fallback font
When a text fallback font is configured, the UI SHALL register it before loading QML and append its family to the existing text roles. The default comes from `text-fallback.otf` under `UC_DATA_HOME`, with `UC_TEXT_FALLBACK_FONT_PATH` taking precedence. An absent or unloadable font SHALL leave the existing typography usable. The icon font SHALL use its existing family list.

#### Scenario: Missing glyph in a device name or media title
- **WHEN** a device name or media title includes a character missing from the primary font but covered by the fallback
- **THEN** the character is drawn while Latin text continues to use the primary family

#### Scenario: No readable fallback font
- **WHEN** no fallback font is available or the specified file cannot be loaded
- **THEN** the UI continues with the existing fonts and the configured file failure is logged
