#!/usr/bin/env python3
"""Draws the placeholder art: icons for hello/ and demo/, the demo's sprite sheet."""
import os
from PIL import Image, ImageDraw
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")

def icon(path, label, sel):
    bg, fg = ((255, 115, 20), (18, 18, 22)) if sel else ((18, 18, 22), (255, 115, 20))
    im = Image.new("RGB", (92, 64), bg)
    d = ImageDraw.Draw(im)
    d.rectangle([34, 12, 57, 35], fill=fg)
    w = d.textlength(label)
    d.text(((92 - w) / 2, 44), label, fill=fg)
    im.save(path)

for folder, label in (("hello", "HELLO"), ("demo", "BASE TEST")):
    os.makedirs(f"{root}/{folder}/assets", exist_ok=True)
    icon(f"{root}/{folder}/assets/icon-uns.png", label, False)
    icon(f"{root}/{folder}/assets/icon-sel.png", label, True)

# 4 frames of 24 x 24: a ball whose highlight moves round. Drawn at 4x and
# reduced; alpha is cut to on/off because the image format has 1-bit alpha.
S = 4
sheet = Image.new("RGBA", (96, 24), (0, 0, 0, 0))
for f, (hx, hy) in enumerate(((7, 7), (15, 7), (15, 15), (7, 15))):
    big = Image.new("RGBA", (24 * S, 24 * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.ellipse([1 * S, 1 * S, 23 * S - 1, 23 * S - 1], fill=(200, 40, 20, 255))
    d.ellipse([3 * S, 3 * S, 21 * S - 1, 21 * S - 1], fill=(255, 115, 20, 255))
    d.ellipse([(hx - 3) * S, (hy - 3) * S, (hx + 3) * S, (hy + 3) * S], fill=(255, 225, 170, 255))
    small = big.resize((24, 24), Image.LANCZOS)
    px = small.load()
    for y in range(24):
        for x in range(24):
            r, g, b, a = px[x, y]
            px[x, y] = (r, g, b, 255) if a >= 128 else (0, 0, 0, 0)
    sheet.paste(small, (f * 24, 0))
sheet.save(f"{root}/demo/assets/ball.png")
print("assets written")
