#!/usr/bin/env python3
"""The custom stages' boss sprites, pixel art of our own design in the arcade's manner (Bolt 05, SPIKE_05_STYLE.md).

    make_boss_art.py --out DIR [--scale N]      writes the boss's pose PNGs (64x64, transparent) and a sheet

An original character, drawn here by rules a hand-pixelling artist follows, not by smooth shapes: hard-edged bands of a
four-step ramp per material (light from the top left), fur tufts breaking every contour, a mixed outline (the lit edges in
their material's own shadow pen, the shaded edges and the gaps between parts in the dark one), one-pixel creases and
highlights, no gradients and no dithering. One 15-pen palette for the whole set. tools/check_art_style.py is the judge.

Task 5.4 draws one pose, the idle one; the rest follow when the owner has approved it.
"""
import argparse
import os

import numpy as np
from PIL import Image

W = H = 64

# pens: 0 clear; the materials' ramps run shadow, base, light, highlight
FUR = [(52, 72, 120), (104, 136, 188), (166, 196, 232), (232, 244, 255)]
SKIN = [(76, 44, 56), (140, 88, 92), (204, 142, 124)]
STEEL = [(36, 40, 56), (84, 92, 112), (158, 168, 186)]
LEATHER = [(64, 36, 28), (124, 74, 44)]
OUTLINE = (16, 20, 44)
EYE = (236, 60, 44)
TUSK = (240, 224, 176)

PENS = {}


def pen(rgb):
    return PENS.setdefault(rgb, len(PENS) + 1)


for ramp in (FUR, SKIN, STEEL, LEATHER):
    for c in ramp:
        pen(c)
pen(OUTLINE), pen(EYE), pen(TUSK)
assert len(PENS) <= 15

LIGHT = (-0.55, -0.83)          # towards the light: up and left


class Canvas:
    """Layers of parts: each pixel keeps its part and its band, a part drawn later covers an earlier one"""

    def __init__(self):
        self.part = np.zeros((H, W), dtype=np.int16)        # 0 none
        self.band = np.zeros((H, W), dtype=np.int16)
        self.ramps = {}
        self.names = {}

    def blob(self, pid, ramp, cx, cy, rx, ry, bias=0.0, tuft=True, rows=None, cols=None):
        """An ellipse of a material, shaded by its surface's direction to the light in hard bands"""
        self.ramps[pid] = ramp
        steps = len(ramp)
        for y in range(H):
            for x in range(W):
                nx, ny = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
                d = nx * nx + ny * ny
                if rows and not rows[0] <= y <= rows[1]:
                    continue
                if cols and not cols[0] <= x <= cols[1]:
                    continue
                edge = d
                if tuft:                                        # fur breaks the contour: a notch every few pixels
                    edge += 0.16 * ((((x >> 1) * 7 + y * 13) % 5) / 4.0 - 0.45) * (1 if d > 0.4 else 0)
                if edge > 1.0:
                    continue
                lit = (nx * LIGHT[0] + ny * LIGHT[1]) * (d ** 0.5)        # -1 (away) .. 1 (toward)
                value = 0.5 + 0.5 * lit * 1.15 - 0.10 * d + bias
                if tuft and ((x >> 1) + y * 3) % 7 == 0:
                    value += 0.09                                # a one-pixel crest on a stroke of fur
                band = min(steps - 1, max(0, int(value * steps)))
                self.part[y, x] = pid
                self.band[y, x] = band

    def poly(self, pid, ramp, points, lit_dir=LIGHT, flat_band=None):
        """A polygon (corners x, y) shaded across its width: lit side first"""
        self.ramps[pid] = ramp
        steps = len(ramp)
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        for y in range(min(ys), max(ys) + 1):
            for x in range(min(xs), max(xs) + 1):
                if inside(points, x + 0.5, y + 0.5):
                    if flat_band is not None:
                        band = flat_band
                    else:
                        u = ((x - min(xs)) / max(1, max(xs) - min(xs)) * -lit_dir[0] * 0.8
                             + (y - min(ys)) / max(1, max(ys) - min(ys)) * -lit_dir[1] * 0.8)
                        band = min(steps - 1, max(0, int((1.0 - u) * steps * 0.9)))
                    self.part[y, x] = pid
                    self.band[y, x] = band

    def pixel(self, x, y, pid, band):
        self.part[y, x] = pid
        self.band[y, x] = band


def inside(points, px, py):
    result, j = False, len(points) - 1
    for i in range(len(points)):
        xi, yi = points[i]
        xj, yj = points[j]
        if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
            result = not result
        j = i
    return result


def render(canvas, extra):
    """Pens: each pixel by its part's ramp and band; then the mixed outline; then the one-pixel details in `extra`"""
    out = np.zeros((H, W), dtype=np.int32)
    for y in range(H):
        for x in range(W):
            p = canvas.part[y, x]
            if p:
                out[y, x] = pen(canvas.ramps[p][canvas.band[y, x]])
    result = out.copy()
    dark = pen(OUTLINE)
    for y in range(H):
        for x in range(W):
            p = canvas.part[y, x]
            if not p:
                continue
            ramp = canvas.ramps[p]
            for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)):
                nx, ny = x + dx, y + dy
                outside = not (0 <= nx < W and 0 <= ny < H) or not canvas.part[ny, nx]
                other = (not outside) and canvas.part[ny, nx] != p
                if outside:
                    # the lit edges (up, left) take the material's own shadow pen, the shaded ones the dark outline
                    result[y, x] = pen(ramp[0]) if (dx, dy) in ((0, -1), (-1, 0)) or ((x >> 1) + y) % 3 == 0 else dark
                    break
                if other and canvas.band[ny, nx] >= 0 and canvas.part[ny, nx] > p:
                    result[y, x] = pen(ramp[0]) if ((x >> 1) + y) % 2 else dark          # a part in front: a seam
                    break
    for (x, y), colour in extra.items():
        if 0 <= x < W and 0 <= y < H and result[y, x]:
            result[y, x] = pen(colour)
    return result


def idle():
    """The boss, standing, facing left: a hulking brute of the snow in a scrap-steel harness"""
    c = Canvas()
    extra = {}
    # legs and feet (parts 1, 2): two thick stumps, the far one behind
    c.blob(1, FUR, 42, 50, 6, 11, rows=(40, 60))                                  # far leg
    c.blob(2, FUR, 24, 51, 8, 11, rows=(40, 60))                                  # near leg
    c.blob(3, LEATHER, 42, 59, 8, 4, tuft=False, rows=(56, 61))                   # far boot
    c.blob(4, LEATHER, 22, 59, 10, 4, tuft=False, rows=(56, 61))                  # near boot
    c.blob(5, FUR, 51, 36, 7, 14)                                                 # far arm, behind the body
    c.blob(6, SKIN, 53, 50, 5, 5, bias=0.12, tuft=False)                          # far fist
    c.blob(7, FUR, 32, 33, 19, 15)                                                # barrel chest
    c.blob(8, FUR, 31, 42, 15, 8)                                                 # heavy belly
    c.poly(9, LEATHER, [(18, 22), (23, 20), (45, 44), (40, 47)])                  # strap over the chest
    c.poly(10, STEEL, [(9, 22), (21, 17), (26, 22), (24, 29), (12, 31)])          # shoulder plate
    c.poly(11, STEEL, [(24, 43), (40, 43), (40, 47), (24, 47)], flat_band=1)      # belt plate
    c.blob(12, FUR, 13, 39, 8, 15)                                                # near arm, hanging forward
    c.blob(13, SKIN, 11, 54, 6, 6, bias=0.12, tuft=False)                         # near fist
    c.blob(14, SKIN, 25, 15, 12, 10, bias=0.2, tuft=False)                        # head, sunk between the shoulders
    c.blob(15, SKIN, 14, 19, 8, 5, bias=0.2, tuft=False)                          # muzzle
    c.blob(16, FUR, 30, 8, 14, 6, rows=(2, 10))                                   # mane
    c.poly(17, [TUSK, TUSK, TUSK, TUSK], [(12, 21), (14, 21), (13, 29), (11, 26)], flat_band=0)    # tusks
    c.poly(18, [TUSK, TUSK, TUSK, TUSK], [(19, 22), (21, 22), (20, 29), (18, 27)], flat_band=0)
    for x in range(16, 34):                                                       # brow ridge in shadow
        extra[(x, 12)] = SKIN[0]
        extra[(x, 13)] = SKIN[0] if x % 3 else OUTLINE
    for x in (18, 19, 26, 27):                                                    # small red eyes under the brow
        extra[(x, 15)] = EYE
    extra[(17, 15)] = extra[(25, 15)] = OUTLINE
    extra[(10, 17)] = extra[(11, 17)] = OUTLINE                                   # nostrils
    for x in range(10, 24):                                                       # mouth line and teeth
        extra[(x, 22)] = OUTLINE
    for x in (15, 17, 22):
        extra[(x, 23)] = TUSK
    extra[(16, 19)] = SKIN[0]
    extra[(17, 20)] = SKIN[0]
    for x, y in ((25, 28), (33, 30), (29, 36), (37, 38), (20, 36), (12, 34), (13, 44), (47, 32), (50, 40), (30, 52), (24, 50)):
        extra[(x, y)] = FUR[0]
        extra[(x + 1, y)] = FUR[0]
    for x, y in ((28, 25), (35, 27), (21, 31), (11, 31), (31, 40), (16, 29)):
        extra[(x, y)] = FUR[3]
    extra[(13, 20)] = extra[(14, 19)] = extra[(15, 19)] = STEEL[2]
    extra[(11, 26)] = extra[(16, 25)] = STEEL[0]
    for x in (27, 28, 31, 32, 35, 36):
        extra[(x, 45)] = STEEL[2]
    return render(c, extra)


POSES = {"idle": idle}


def to_image(pens):
    palette = {v: k for k, v in PENS.items()}
    rgba = np.zeros((H, W, 4), dtype=np.uint8)
    for y in range(H):
        for x in range(W):
            if pens[y, x]:
                rgba[y, x, :3] = palette[int(pens[y, x])]
                rgba[y, x, 3] = 255
    return Image.fromarray(rgba, "RGBA")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--out", required=True)
    parser.add_argument("--scale", type=int, default=1)
    args = parser.parse_args()
    os.makedirs(args.out, exist_ok=True)
    for name, make in POSES.items():
        image = to_image(make())
        image.save(os.path.join(args.out, "boss_%s.png" % name))
        if args.scale > 1:
            image.resize((W * args.scale, H * args.scale), Image.NEAREST).save(
                os.path.join(args.out, "boss_%s_x%d.png" % (name, args.scale)))


if __name__ == "__main__":
    main()
