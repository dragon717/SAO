"""Bake the spell medallions and stave atlas from a Small Magic v2.2.1 checkout.

Usage: python3 tools/art/bake_small_magic.py /path/to/small-magic
Requires Pillow. Stave geometry and the seeded dice follow meadow/world.js and noise.js.
"""
from pathlib import Path
import math
import sys

from PIL import Image, ImageDraw

OUTPUT = Path(__file__).resolve().parents[2] / "art/effects/small_magic"


def bake_runes():
    seed = 77

    def roll():
        nonlocal seed
        seed = (seed * 1664525 + 1013904223) & 0xFFFFFFFF
        return seed / 4294967296

    scale = 8
    image = Image.new("L", (512 * scale, 256 * scale))
    draw = ImageDraw.Draw(image)

    def dot(point, radius):
        x, y = point
        draw.ellipse(((x - radius) * scale, (y - radius) * scale,
                      (x + radius) * scale, (y + radius) * scale), fill=255)

    for k in range(32):
        def point(c, r):
            return (k % 8 * 64 + 20 + c * 12, k // 8 * 64 + 10 + r * 11)

        def line(a, b):
            draw.line([tuple(v * scale for v in p) for p in (a, b)], fill=255, width=36)
            dot(a, 2.25)
            dot(b, 2.25)

        stave = math.floor(roll() * 3)
        if roll() < 0.85:
            line(point(stave, 0), point(stave, 4))
        for _ in range(2 + math.floor(roll() * 2)):
            r0 = math.floor(roll() * 4)
            c1 = (stave + 1 + math.floor(roll() * 2)) % 3
            r1 = min(4, max(0, r0 + (1 if roll() < 0.5 else -1) * (1 + math.floor(roll() * 2))))
            line(point(stave, r0), point(c1, r1))
            if roll() < 0.35:
                line(point(c1, r1), point(stave, min(4, r1 + 1)))
        if roll() < 0.3:
            dot(point(math.floor(roll() * 3), math.floor(roll() * 5)), 3.2)
    # Match the original CanvasTexture's flipped WebGL upload in all shader lookups.
    return image.resize((512, 256), Image.LANCZOS).transpose(Image.FLIP_TOP_BOTTOM)


def bake(source):
    OUTPUT.mkdir(exist_ok=True, parents=True)
    medallions = Image.new("RGBA", (768, 768))
    for index in range(9):
        with Image.open(source / "public/ui" / f"{index + 1}.webp") as badge:
            assert badge.size == (256, 256)
            medallions.paste(badge.convert("RGBA"), (index % 3 * 256, index // 3 * 256))
    medallions.save(OUTPUT / "medallions.png", optimize=True)
    bake_runes().save(OUTPUT / "runes.png", optimize=True)


if __name__ == "__main__":
    bake(Path(sys.argv[1]))
