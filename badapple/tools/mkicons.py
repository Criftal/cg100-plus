#!/usr/bin/env python3
"""The two menu icons (92 x 64): an original drawing of an apple, half black
and half white. Run from anywhere: python3 -I badapple/tools/mkicons.py"""
import os

from PIL import Image, ImageDraw

S = 4                                    # drawn at 4x, then scaled down
W, H = 92, 64


def apple(ink):
    """The apple as a mask: two lobes, a bite-free bottom, stem and leaf."""
    m = Image.new("L", (W * S, H * S), 0)
    d = ImageDraw.Draw(m)

    def box(x0, y0, x1, y1):
        return [x0 * S, y0 * S, x1 * S, y1 * S]
    d.ellipse(box(26, 15, 52, 49), fill=ink)
    d.ellipse(box(40, 15, 66, 49), fill=ink)
    d.ellipse(box(31, 28, 49, 55), fill=ink)
    d.ellipse(box(43, 28, 61, 55), fill=ink)
    d.line(box(46, 21, 49, 8), fill=ink, width=3 * S)
    d.polygon([(p[0] * S, p[1] * S) for p in
               [(49, 12), (54, 6), (63, 5), (59, 11), (52, 14)]], fill=ink)
    return m


def icon(left, right):
    """Left half of the card in one colour with the apple in the other."""
    img = Image.new("RGB", (W * S, H * S), left)
    ImageDraw.Draw(img).rectangle([W * S // 2, 0, W * S, H * S], fill=right)
    mask = apple(255)
    flipped = Image.new("RGB", img.size, right)
    ImageDraw.Draw(flipped).rectangle([W * S // 2, 0, W * S, H * S], fill=left)
    img.paste(flipped, (0, 0), mask)
    return img.resize((W, H), Image.LANCZOS)


assets = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
icon((235, 235, 235), (16, 16, 16)).save(os.path.join(assets, "icon-uns.png"))
sel = icon((255, 255, 255), (0, 0, 0))
ImageDraw.Draw(sel).rectangle([0, 0, W - 1, H - 1], outline=(255, 112, 16), width=3)
sel.save(os.path.join(assets, "icon-sel.png"))
