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

# pens (index 0 clear), saturated as the arcade's are; 15 in all
PALETTE = {
    "ol": (14, 12, 32),         # outline
    "r0": (112, 14, 36), "r1": (196, 28, 44), "r2": (244, 92, 68),          # jersey: shadow, base, light
    "w0": (112, 124, 170), "w1": (196, 208, 236), "w2": (252, 252, 255),    # pads: shadow, base, highlight
    "m0": (146, 120, 84), "m1": (222, 204, 160),                            # mask: shadow, base
    "g0": (150, 90, 20), "g1": (248, 176, 36),                              # gloves: shadow, base
    "k0": (36, 40, 84), "k1": (74, 80, 140),                                # skates and trousers: shadow, base
    "bl": (176, 190, 208),                                                  # blades
    "ey": (92, 236, 252),                                                   # eyes
}
PEN = {name: i + 1 for i, name in enumerate(PALETTE)}
assert len(PEN) <= 15


class Art:
    """A pen array drawn in painter's order; each pixel also remembers the pen its lit edge takes"""

    def __init__(self):
        self.pens = np.zeros((H, W), dtype=np.int32)
        self.lit = np.zeros((H, W), dtype=np.int32)

    def poly(self, name, points, lit=None):
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        for y in range(min(ys), max(ys) + 1):
            for x in range(min(xs), max(xs) + 1):
                if inside(points, x + 0.5, y + 0.5):
                    self.pens[y, x] = PEN[name]
                    self.lit[y, x] = PEN[lit or name]

    def rect(self, name, x0, y0, x1, y1, lit=None):
        self.poly(name, [(x0, y0), (x1 + 1, y0), (x1 + 1, y1 + 1), (x0, y1 + 1)], lit)

    def dots(self, name, points):
        for x, y in points:
            if self.pens[y, x]:
                self.pens[y, x] = PEN[name]

    def line(self, name, x0, y0, x1, y1):
        steps = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(steps + 1):
            x, y = x0 + (x1 - x0) * i // steps, y0 + (y1 - y0) * i // steps
            if self.pens[y, x]:
                self.pens[y, x] = PEN[name]


def inside(points, px, py):
    result, j = False, len(points) - 1
    for i in range(len(points)):
        xi, yi = points[i]
        xj, yj = points[j]
        if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
            result = not result
        j = i
    return result


def finish(art):
    """The outline: dark on the shaded edges (right, below), the part's own shadow pen on the lit ones (above, left)"""
    pens = art.pens.copy()
    for y in range(H):
        for x in range(W):
            if not art.pens[y, x]:
                continue
            for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)):
                nx, ny = x + dx, y + dy
                if not (0 <= nx < W and 0 <= ny < H) or not art.pens[ny, nx]:
                    lit = (dx, dy) in ((0, -1), (-1, 0))
                    own = art.lit[y, x] != art.pens[y, x]
                    pens[y, x] = art.lit[y, x] if own and (lit or ((x >> 1) % 3 == 0 if dy else (y >> 1) % 3)) else PEN["ol"]
                    break
    return pens


def idle():
    """A hulking ice-hockey brute, facing left: a goalie's mask with glowing eyes, jersey, big pads, gold gauntlets, skates"""
    a = Art()
    # far arm and glove, behind (right of the picture)
    a.poly("r1", [(45, 21), (54, 24), (55, 38), (48, 41), (44, 31)], "r0")
    a.poly("r0", [(50, 26), (54, 26), (55, 38), (51, 40)])
    a.poly("g1", [(47, 39), (56, 37), (58, 48), (49, 50)], "g0")
    a.poly("g0", [(53, 41), (57, 40), (58, 48), (54, 49)])
    a.dots("g0", [(50, 44), (51, 44), (52, 44)])
    # legs: trousers between, pads over them, each knee a hard block
    a.rect("k0", 28, 38, 36, 57, "k1")
    a.poly("w1", [(34, 37), (46, 37), (47, 56), (35, 57)], "w0")
    a.poly("w0", [(42, 39), (46, 39), (47, 56), (43, 57)])
    a.rect("w2", 36, 39, 37, 47)
    a.poly("w1", [(16, 37), (31, 37), (31, 57), (15, 57)], "w0")
    a.poly("w0", [(27, 39), (31, 39), (31, 57), (27, 57)])
    a.rect("w2", 18, 39, 19, 49)
    for y in (44, 50):                                  # the pads' stitched ribs
        a.line("w0", 17, y, 29, y)
        a.line("w0", 36, y, 44, y)
    # skates: dark boots, a blade under each
    a.poly("k0", [(33, 56), (48, 56), (50, 61), (31, 61)], "k1")
    a.poly("k0", [(12, 56), (31, 56), (31, 61), (9, 61)], "k1")
    a.line("bl", 30, 62, 50, 62)
    a.line("bl", 8, 62, 31, 62)
    a.dots("w2", [(14, 58), (13, 59), (35, 58), (34, 59)])
    # torso: the jersey, broad at the shoulders, tapering to the belt, a white band across the chest
    a.poly("r1", [(13, 23), (25, 20), (38, 20), (49, 25), (46, 40), (19, 40), (14, 31)], "r0")
    a.poly("r0", [(38, 21), (49, 25), (46, 40), (37, 40)])
    a.poly("r2", [(16, 24), (26, 21), (22, 28), (15, 29)])
    a.rect("w1", 16, 30, 47, 32, "w0")
    a.rect("w2", 17, 30, 26, 30)
    a.rect("w0", 37, 32, 47, 32)
    a.poly("k0", [(19, 38), (45, 38), (46, 41), (18, 41)], "k1")                    # the belt
    a.rect("g1", 29, 38, 35, 41, "g0")                                         # the buckle
    a.rect("g0", 33, 39, 35, 41)
    # near shoulder pad and arm, hanging forward on the left, a gold gauntlet at the end
    a.poly("w1", [(4, 21), (17, 18), (23, 24), (21, 32), (8, 33), (3, 27)], "w0")
    a.poly("w0", [(15, 26), (22, 24), (21, 32), (8, 33)])
    a.poly("w2", [(6, 22), (14, 19), (13, 22), (7, 26)])
    a.poly("r1", [(6, 31), (17, 31), (18, 41), (8, 43)], "r0")
    a.poly("r0", [(13, 32), (17, 32), (18, 41), (13, 42)])
    a.poly("g1", [(3, 40), (17, 40), (19, 53), (7, 56), (2, 48)], "g0")
    a.poly("g0", [(13, 43), (18, 42), (19, 53), (11, 55)])
    a.poly("r2", [(4, 42), (11, 41), (8, 47), (4, 48)])
    a.line("g0", 5, 50, 16, 51)
    # head: a goalie's mask, a cage of slits, two glowing eyes; a red crest above; a collar below
    a.poly("r1", [(21, 18), (37, 18), (40, 24), (18, 24)], "r0")
    a.poly("m1", [(21, 5), (35, 5), (37, 12), (35, 20), (28, 23), (21, 20), (19, 12)], "m0")
    a.poly("m0", [(31, 7), (35, 6), (37, 12), (35, 20), (31, 22)])
    a.poly("r1", [(23, 1), (33, 1), (36, 5), (21, 5)], "r0")
    a.rect("r0", 31, 2, 35, 4)
    a.rect("ey", 22, 10, 24, 12)
    a.rect("ey", 29, 10, 31, 12)
    for x in (22, 26, 30, 34):                           # the cage: dark slits
        a.line("ol", x, 14, x, 21)
    a.line("ol", 20, 16, 36, 16)
    a.line("ol", 21, 19, 35, 19)
    a.line("ol", 23, 8, 34, 8)
    a.dots("w2", [(23, 6), (24, 6)])
    a.rect("w1", 23, 22, 33, 23, "w0")                   # the throat guard
    return finish(a)


POSES = {"idle": idle}


def to_image(pens):
    colours = list(PALETTE.values())
    rgba = np.zeros((H, W, 4), dtype=np.uint8)
    for y in range(H):
        for x in range(W):
            if pens[y, x]:
                rgba[y, x, :3] = colours[int(pens[y, x]) - 1]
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
