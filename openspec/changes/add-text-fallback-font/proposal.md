## Why

Remote Two and Remote 3 can receive Unicode device names and media metadata, but some characters appear as missing glyphs. See unfoldedcircle/integration-appletv#92.

## Scope

Let the UI load a text fallback font from a firmware-provided path or the custom UI's data directory. Preserve the existing text roles and icon font. This requires no Core API changes.

## Modified Capabilities

- `ui-resources`: Optional fallback font for text.
