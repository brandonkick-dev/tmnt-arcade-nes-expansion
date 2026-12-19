#!/usr/bin/env python3
"""Style checker for the custom stages' art (Bolt 05 Task 5.3, rules measured in docs/SPIKE_05_STYLE.md).

    check_art_style.py [--set] IMAGE.png ...     check each image (with --set, all as one set: one palette)
    check_art_style.py --survey DIR              print the same measures over the arcade's extracted sheets
                                                 (DIR = build/assets/sprites), to set the limits from
    check_art_style.py --self-test

Rules a sprite must meet to sit beside the arcade's own (the arcade's sprites: 11-15 pens, 16x16 cells, a mixed outline,
almost no dithering, busy 1-2 pixel detail). Exit 1 if any image breaks one. Reads pictures only: it holds no game data.
"""
import argparse
import os
import sys
import tempfile

import numpy as np
from PIL import Image

# The limits. Rules 1 and 2 are the hardware's; the others are set from the survey of the arcade's sheets with room to spare
# (LIMITS_NOTE; --survey DIR --prefix enemy_ over the 159 character sheets: edge pen p95 .48, checker p95 .065, short runs
# min .45, cell colours p95 13, flat run p95 51), at or past the 95th percentile, so art the arcade's own would pass.
MAX_PENS = 15                   # opaque pens in a sprite set's one palette
CELL = 16                       # sizes are whole cells
MAX_EDGE_PEN = 0.50             # no one pen on more than this share of the edge pixels (no uniform outline)
MAX_CHECKER = 0.08              # share of opaque pixels that sit between two equal neighbours unlike themselves
MIN_SHORT_RUNS = 0.45           # share of horizontal runs that are 1 or 2 pixels long
MAX_CELL_COLOURS = 14           # colours in any one 16x16 cell
MAX_FLAT_RUN = 56               # the longest horizontal run of one pen, in pixels
LIMITS_NOTE = "see docs/SPIKE_05_STYLE.md; thresholds from tools/check_art_style.py --survey"


def load(path):
    """An image as (indexes, palette): indexes 0 is clear, then one number per distinct opaque colour"""
    image = Image.open(path)
    if image.mode == "P" and "transparency" not in image.info and image.getpalette() is not None:
        indexes = np.array(image)
        pens = np.where(indexes == 0, 0, indexes)
        return pens, None
    rgba = np.array(image.convert("RGBA"))
    opaque = rgba[:, :, 3] >= 128
    colours = {}
    pens = np.zeros(opaque.shape, dtype=np.int32)
    for y, x in zip(*np.nonzero(opaque)):
        pens[y, x] = colours.setdefault(tuple(int(v) for v in rgba[y, x, :3]), len(colours) + 1)
    return pens, colours


def measure(pens):
    """The measures of one picture (a 2-D array of pen numbers, 0 clear)"""
    height, width = pens.shape
    padded = np.pad(pens, 1, constant_values=0)
    opaque = pens != 0
    edge = opaque & ((padded[1:-1, 2:] == 0) | (padded[1:-1, :-2] == 0) | (padded[2:, 1:-1] == 0) | (padded[:-2, 1:-1] == 0))
    edge_pens = np.bincount(pens[edge].ravel()) if edge.any() else np.array([0])
    edge_share = float(edge_pens.max() / max(edge.sum(), 1))
    left, right = pens[:, :-2], pens[:, 2:]
    middle = pens[:, 1:-1]
    checker = float(((middle != 0) & (left == right) & (left != 0) & (middle != left)).sum() / max(opaque.sum(), 1))
    runs = []
    for row in pens:
        x = 0
        while x < width:
            if row[x] == 0:
                x += 1
                continue
            start = x
            while x < width and row[x] == row[start]:
                x += 1
            runs.append(x - start)
    runs = np.array(runs or [1])
    cells = [len(set(pens[y:y + CELL, x:x + CELL].ravel().tolist()) - {0})
             for y in range(0, height - CELL + 1, CELL) for x in range(0, width - CELL + 1, CELL)]
    return {"size": (width, height), "pens": len(set(pens.ravel().tolist()) - {0}), "edge_pen": edge_share,
            "checker": checker, "short_runs": float((runs <= 2).mean()), "flat_run": int(runs.max()),
            "cell_colours": max(cells or [0])}


def violations(name, m):
    found = []
    if m["size"][0] % CELL or m["size"][1] % CELL:
        found.append("%s: size %dx%d is not whole 16x16 cells" % (name, *m["size"]))
    if m["edge_pen"] > MAX_EDGE_PEN:
        found.append("%s: one pen on %.0f%% of the edge (uniform outline; limit %.0f%%)"
                     % (name, 100 * m["edge_pen"], 100 * MAX_EDGE_PEN))
    if m["checker"] > MAX_CHECKER:
        found.append("%s: dithered, %.1f%% checker pixels (limit %.0f%%)" % (name, 100 * m["checker"], 100 * MAX_CHECKER))
    if m["short_runs"] < MIN_SHORT_RUNS:
        found.append("%s: flat fills, only %.0f%% of runs are 1-2 pixels (limit %.0f%%)"
                     % (name, 100 * m["short_runs"], 100 * MIN_SHORT_RUNS))
    if m["flat_run"] > MAX_FLAT_RUN:
        found.append("%s: a run of %d pixels of one pen (limit %d)" % (name, m["flat_run"], MAX_FLAT_RUN))
    if m["cell_colours"] > MAX_CELL_COLOURS:
        found.append("%s: %d colours in one 16x16 cell (limit %d)" % (name, m["cell_colours"], MAX_CELL_COLOURS))
    return found


def check_paths(paths, as_set):
    found, palette = [], set()
    for path in paths:
        pens, colours = load(path)
        m = measure(pens)
        found += violations(os.path.basename(path), m)
        if colours is not None:
            palette |= set(colours)
        elif m["pens"] > MAX_PENS:
            found.append("%s: %d pens (limit %d)" % (os.path.basename(path), m["pens"], MAX_PENS))
    if (as_set or len(paths) == 1) and len(palette) > MAX_PENS:
        found.append("the set uses %d opaque colours (limit %d: one 4-bit palette)" % (len(palette), MAX_PENS))
    return found


def survey(folder, prefix=""):
    rows = {key: [] for key in ("pens", "edge_pen", "checker", "short_runs", "flat_run", "cell_colours")}
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".png") or not name.startswith(prefix):
            continue
        m = measure(load(os.path.join(folder, name))[0])
        if m["pens"] < 4:
            continue
        for key in rows:
            rows[key].append(m[key])
    print("%d sheets" % len(rows["pens"]))
    for key, values in rows.items():
        v = np.array(values, dtype=float)
        print("%-13s min %.3f  p05 %.3f  median %.3f  p95 %.3f  max %.3f" % (key, v.min(), np.percentile(v, 5),
              np.median(v), np.percentile(v, 95), v.max()))


def self_test():
    with tempfile.TemporaryDirectory() as folder:
        flat = np.zeros((64, 64, 4), dtype=np.uint8)
        flat[8:56, 8:56] = (200, 60, 60, 255)               # one flat block, one edge pen
        Image.fromarray(flat).save(os.path.join(folder, "flat.png"))
        busy = np.zeros((64, 64, 4), dtype=np.uint8)
        pal = [(30, 20, 20), (90, 40, 30), (150, 80, 60), (200, 140, 100), (240, 200, 160), (60, 60, 90), (110, 110, 150)]
        for y in range(8, 56):                              # hard-edged bands two pixels wide, no gradient or noise
            for x in range(8, 56):
                busy[y, x] = pal[2 + (x // 2 + (y // 2) * 2 + (y // 6)) % 4] + (255,)
        for x in range(8, 56):
            busy[8, x] = pal[x % 2] + (255,)
            busy[55, x] = pal[(x // 2) % 3] + (255,)
        for y in range(8, 56):
            busy[y, 8] = pal[(y // 2) % 3 + 2] + (255,)
            busy[y, 55] = pal[y % 2 + 1] + (255,)
        Image.fromarray(busy).save(os.path.join(folder, "busy.png"))
        assert check_paths([os.path.join(folder, "flat.png")], False), "a flat block must fail"
        assert not check_paths([os.path.join(folder, "busy.png")], False), check_paths([os.path.join(folder, "busy.png")], False)
        odd = np.zeros((60, 60, 4), dtype=np.uint8)
        odd[:, :] = 255
        Image.fromarray(odd).save(os.path.join(folder, "odd.png"))
        assert any("whole 16x16" in v for v in check_paths([os.path.join(folder, "odd.png")], False))
        many = np.zeros((16, 64, 4), dtype=np.uint8)
        for x in range(64):
            many[:, x] = (x * 3 + 5, 10, 200, 255)
        Image.fromarray(many).save(os.path.join(folder, "many.png"))
        assert any("opaque colours" in v for v in check_paths([os.path.join(folder, "many.png")], False))
    print("check_art_style self-test passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("images", nargs="*")
    parser.add_argument("--set", action="store_true", help="the images are one set sharing one palette")
    parser.add_argument("--survey", metavar="DIR")
    parser.add_argument("--prefix", default="", help="with --survey: only sheets whose name starts so (enemy_)")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    if args.survey:
        survey(args.survey, args.prefix)
        return 0
    if not args.images:
        parser.error("no images")
    problems = check_paths(args.images, args.set)
    for problem in problems:
        print("STYLE:", problem)
    if not problems:
        print("style ok: %d image(s)" % len(args.images))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
