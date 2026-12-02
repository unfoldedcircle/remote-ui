#!/usr/bin/env python3
"""Crop casa's depth-clock scenes to the band the Remote's page header draws.

The pictures themselves are not in this repository: they are casa's, several megabytes of them, and
whether a scene set belongs in a static aarch64 binary is the open tier-two question of
design.md Q-2. This is the recipe, so anyone with a casa checkout can make them.

    python3 spike-assets/make-scenes.py [--src DIR] [--out DIR]

Two files per scene, not casa's three. The frosted copy earns nothing at this size: checked on the
device-sized render across two captures, no part of the photograph is identifiable inside a digit,
and the fill reads as a plain gradient. The digits are filled from the photo itself instead.

The crop costs almost nothing. The header's band is 480 x 275, which is 1.745:1, and the photos are
1.778:1 - so a band keeps about 1885 of 1920 px of width and the landscape survives. Cropping the
same photo to a 480 x 800 portrait would have kept a third of it.
"""
import argparse
import os
import sys

BAND = (480, 275)


def band(path, mode, target=BAND):
    from PIL import Image

    image = Image.open(path).convert(mode)
    width, height = image.size
    ratio = target[0] / target[1]
    # the widest band of the header's aspect that fits, anchored at the top so sky and ridge stay
    if width / ratio <= height:
        box = (width, round(width / ratio))
    else:
        box = (round(height * ratio), height)
    left = (width - box[0]) // 2
    return image.crop((left, 0, left + box[0], box[1])).resize(target, Image.LANCZOS)


def luminance(image, top, bottom):
    """Mean brightness of a horizontal band, 0..1 - casa's skyLum, measured on the cropped band.

    casa measures the top third of the full photo and switches to lighter chrome under 0.42
    (casa-v3-scenes.js). The crop changes the picture, so this measures what is actually drawn, and
    it measures two bands rather than one: the sky the clock stands in, and the lower part the
    now-playing block sits over, which is a different question and a different answer.
    """
    from PIL import ImageStat

    width, height = image.size
    band = image.convert("L").crop((0, int(height * top), width, int(height * bottom)))
    return round(ImageStat.Stat(band).mean[0] / 255, 3)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--src", default=os.path.expanduser("~/ha-config/www/casa/scenes"))
    parser.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "scenes"))
    args = parser.parse_args()

    if not os.path.isdir(args.src):
        sys.exit(f"no scenes at {args.src} - pass --src")

    os.makedirs(args.out, exist_ok=True)
    ids = sorted(
        name[len("scene-"):-len(".jpg")]
        for name in os.listdir(args.src)
        if name.startswith("scene-") and name.endswith(".jpg") and "-glass" not in name
    )

    made = 0
    index = {}
    for scene in ids:
        photo = os.path.join(args.src, f"scene-{scene}.jpg")
        cutout = os.path.join(args.src, f"scene-{scene}-fg.webp")
        if not os.path.exists(cutout):
            print(f"  {scene}: no foreground, skipped")
            continue
        cropped = band(photo, "RGB")
        cropped.save(os.path.join(args.out, f"scene-{scene}.jpg"), quality=88)
        # PNG, because this Qt build has no webp image plugin
        band(cutout, "RGBA").save(os.path.join(args.out, f"scene-{scene}-fg.png"))
        index[scene] = {"sky": luminance(cropped, 0.0, 0.34), "low": luminance(cropped, 0.62, 1.0)}
        made += 1

    import json

    with open(os.path.join(args.out, "scenes.json"), "w", encoding="utf-8") as handle:
        json.dump(index, handle, indent=2, sort_keys=True)

    bright = sorted(k for k, v in index.items() if v["sky"] >= 0.42)
    print(f"{made} scene(s) -> {args.out}")
    print(f"{len(bright)} with a bright sky (>= 0.42): {', '.join(bright) if bright else 'none'}")


if __name__ == "__main__":
    main()
