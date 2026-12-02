# Scene assets — the recipe

The scenes themselves now live in `resources/scenes/` and are compiled into the binary, so a room
draws one wherever the UI runs. This folder keeps the tool that makes them and one scene's three
files from the original spike.

Not product code. These three files exist so the `spike/casa-scene` branch can be rebuilt and looked
at again; the branch is a question answered with a picture, not a feature.

They are one scene of casa's depth clock (`~/ha-config/www/casa/casa-v3-scenes.js`, scene `dolomites`),
cropped from 1920 x 1080 to the 480 x 275 the page header draws:

| File | What it is |
| ---- | ---------- |
| `scene-dolomites.jpg` | the photo, behind the clock |
| `scene-dolomites-glass.jpg` | a frosted copy of the same frame; the digits are filled with it, so they show the blurred photo from exactly where they sit |
| `scene-dolomites-fg.png` | the foreground cut out, drawn OVER the digits so the skyline overlaps them (casa ships this as `.webp`; converted because the Qt build has no webp image plugin) |

The crop keeps 1885 of the photo's 1920 px of width: a header of 480 x 275 is 1.745:1 and the photo
is 1.778:1, so almost nothing of the landscape is lost. That is the finding that makes any of this
possible — a portrait crop to 480 x 800 would have thrown away two thirds of the width.

## Running the branch

Nothing is needed: the scenes are compiled in. To try a different set without rebuilding, point
`UC_SCENE_DIR` at a directory of them:

```shell
UC_SCENE_DIR="$PWD/some-scenes" make run-macos
```

To rebuild the committed set from a casa checkout:

```shell
python3 spike-assets/make-scenes.py --out resources/scenes
```
