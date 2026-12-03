## Current State

At upstream `fc619ea`, entity names and media titles already reach QML as Unicode strings and use the shared Poppins roles. The static device build uses Qt 5.15 and the service maps the custom bundle's data directory into its sandbox.

## Decisions

- Register one optional font at startup and use the actual family reported by Qt as a secondary family in the shared text roles. Keep the declared family, style and pixel size for existing text.
- Keep the font file outside the source patch. Request upstream approval before adding or shipping a third-party font.
- Missing files in the default location are allowed. Log a warning when an explicitly configured font cannot be loaded. Existing icon rendering is independent.
- Use a CJK regular font to validate mixed text without changing translations or integration data. The font's regional glyph standards and device memory impact need confirmation before firmware distribution.

## Verification

Exercise the device-name and media-title typography with Chinese, Japanese, Korean, and Latin samples in Qt. Verify the same screens on a Remote Two when a device test is approved.
