#!/usr/bin/env python3
"""The Snow Park's background, built from the owner's own extracted tiles (Bolt 04 Task 4.21).

    make_park_art.py --assets DIR --out DIR      writes park_art.h and park_colours.json

From the ground up, as the owner reads the NES stage: snow, a railing, a river, the far railing, bushes, the New York
skyline on blue sky; near the corridor's end the drill, up out of the snow. The skyline, the grain of the water, snow and
metal and the end wall's bricks are tiles of the arcade's own, named here by their ROM codes and recoloured as the game
builds; the bushes, railings' shapes, snow and drill are ours. What this writes holds Konami's graphics: it goes into
build/gen only, never into git, and a program built with it is not to be passed on.
"""
import argparse
import json
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw

PERIOD = 128                    # the scene repeats every PERIOD pixels, so that it is few blocks
COLS, ROWS = 64, 8              # the corridor's map (custom/stages/stage_map.h), row 0 the bottom
WALL_X = 57 * 32 + 10           # where the end wall begins at the back of the floor (it runs out at 45 degrees)
DRILL_LEFT = 53 * 32 + 8
TOP = 16                        # screen line y is the map picture's line y + TOP
MAX_BLOCKS, MAX_PALETTES = 64, 8
HOLE_PHASE, HOLE_ROWS = 1, (1, 2)    # where a hole can be (custom/stages/snow_holes.h): its column in 4, its floor row

# how light each of a source's pens is in the arcade (measured from its frames): its recolouring keeps that order
BRICK_PENS = {1: 99, 2: 115, 3: 140, 6: 89, 7: 123, 8: 172, 9: 131, 10: 181, 11: 220, 12: 87, 13: 62, 14: 149, 15: 198}
METAL_PENS = {1: 99, 2: 115, 3: 140, 4: 222, 15: 198}
WATER_PENS = {1: 55, 2: 94, 3: 72, 4: 61, 5: 68, 6: 80, 7: 91, 12: 75, 13: 82, 14: 74}

STONE_DARK = (32, 56, 72)
BRICK = [(24, 24, 48), (48, 48, 80), (72, 72, 104), (88, 96, 128), (112, 120, 152), (136, 152, 176), (176, 192, 208),
         (216, 224, 240)]
IRON = [(8, 8, 16), (24, 24, 40), (48, 56, 72), (80, 88, 104), (128, 144, 160), (192, 208, 224)]
BUSH_BACK = [(8, 24, 24), (16, 40, 32), (24, 56, 40), (32, 64, 48), (48, 88, 64)]
BUSH_FRONT = [(16, 40, 32), (24, 56, 40), (40, 80, 48), (64, 112, 64), (104, 152, 96)]
WATER = [(8, 32, 64), (16, 56, 96), (24, 80, 120), (40, 104, 144), (72, 136, 168), (152, 200, 216)]
white, mid = (248, 248, 248), (200, 216, 240)


class Tiles:
    """The extracted tile sheets (assets tiles/): a tile by its ROM code. With no assets, none: each picture is then one
    flat colour, so that the game still builds (the park is plain)"""

    def __init__(self, assets):
        self.where, self.sheets, self.folder = {}, {}, None
        if assets is None:
            return
        folder = os.path.join(assets, "tiles")
        with open(os.path.join(folder, "tilesets.txt")) as listing:
            for line in listing:
                if line.startswith("#") or not line.strip():
                    continue
                name, *parts = line.split()
                codes = []
                for part in parts:
                    first, _, last = part.partition("-")
                    codes += range(int(first, 16), int(last or first, 16) + 1)
                for n, code in enumerate(codes):
                    self.where.setdefault(code, (name, n))
        self.folder = folder

    def tile(self, code):
        """Its pixels (pen numbers) and the sheet's colours"""
        name, n = self.where[code]
        if name not in self.sheets:
            image = Image.open(os.path.join(self.folder, name + ".png"))
            self.sheets[name] = (np.array(image), np.array(image.getpalette(), np.uint8).reshape(-1, 3))
        pixels, colours = self.sheets[name]
        return pixels[n // 16 * 8:n // 16 * 8 + 8, n % 16 * 8:n % 16 * 8 + 8], colours

    def picture(self, rows, pens=None, ramp=None):
        """Tiles side by side, row by row: in their own colours, or each pen as the ramp's colour of its lightness"""
        if self.folder is None:
            flat = ramp[len(ramp) // 2] if ramp else (0, 144, 248)
            return Image.new("RGB", (len(rows[0]) * 8, len(rows) * 8), flat)
        out = np.zeros((len(rows) * 8, len(rows[0]) * 8, 3), np.uint8)
        for y, row in enumerate(rows):
            for x, code in enumerate(row):
                pixels, colours = self.tile(code)
                if ramp is None:
                    rgb = colours[pixels]
                else:
                    low, high = min(pens.values()), max(pens.values())
                    table = np.array([ramp[min(len(ramp) - 1, int((pens.get(p, low) - low) / max(high - low, 1) * len(ramp)))]
                                      for p in range(16)], np.uint8)
                    rgb = table[pixels & 15]
                out[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = rgb
        return Image.fromarray(out)


def row_of(first, count):
    return list(range(first, first + count))


def scene(tiles):
    """One period of the park, three times over (what hangs across an edge comes out whole in the middle one)"""
    width = PERIOD * 3
    rng = random.Random(3)
    canvas = Image.new("RGB", (width, ROWS * 32), (0, 144, 248))
    d = ImageDraw.Draw(canvas)

    def lay(picture, y, height=None):
        for yy in range(y, y + (height or picture.height), picture.height):
            for x in range(0, width, picture.width):
                canvas.paste(picture, (x, yy + TOP))

    def thrice(fn):
        for k in (0, PERIOD, PERIOD * 2):
            fn(k)

    # the sky and the skyline
    lay(tiles.picture([row_of(0x22C0, 4) + row_of(0x22C6, 4)]), -TOP, TOP + 56)
    lay(tiles.picture([row_of(0x2380, 16), row_of(0x2390, 16), row_of(0x23A0, 16)]), 52)
    # bushes on the far bank, snow lying on their crowns
    grain = [row_of(first, 4) for first in (0x1340, 0x1350, 0x1360, 0x1370)]
    for base, radius, ramp, shift in ((86, 10, BUSH_BACK, 0), (92, 9, BUSH_FRONT, 8)):
        texture = tiles.picture(grain, WATER_PENS, ramp)
        for i in range(PERIOD // 16):
            cy, r = base + rng.randint(-2, 2) + TOP, radius + rng.randint(-1, 2)
            flecks = [(rng.randint(-r + 3, r - 3), rng.randint(1, r - 2)) for _ in range(5)]

            def bush(k, x=i * 16 + shift, cy=cy, r=r, flecks=flecks, texture=texture):
                x += k
                mask = Image.new("L", (r * 2 + 1, r * 2 + 1), 0)
                ImageDraw.Draw(mask).ellipse([0, 0, r * 2, r * 2], fill=255)
                leaves = Image.new("RGB", mask.size)
                for yy in range(0, mask.height, 32):
                    for xx in range(0, mask.width, 32):
                        leaves.paste(texture, (xx, yy))
                canvas.paste(leaves, (x - r, cy - r), mask)
                d.arc([x - r, cy - r, x + r, cy + r], 200, 330, fill=(216, 232, 248), width=2)
                for dx, dy in flecks:
                    d.point((x + dx, cy - dy), fill=white)
                    d.point((x + dx + 1, cy - dy), fill=mid)
            thrice(bush)
    d.rectangle([0, 95 + TOP, width, 101 + TOP], fill=(216, 232, 248))
    d.line([0, 101 + TOP, width, 101 + TOP], fill=(128, 152, 192))
    # the river
    lay(tiles.picture(grain, WATER_PENS, WATER), 102, 46)
    for _ in range(10):
        x, y, long = rng.randint(0, PERIOD - 1), rng.randint(105, 124) + TOP, rng.randint(4, 11)
        thrice(lambda k: d.line([x + k, y, x + k + long, y], fill=(104, 168, 192)))
    # the railings, their metal the street's drainpipe
    pipe = tiles.picture([[0x409F, 0x409A]] * 4, METAL_PENS, IRON)

    def railing(top, height, spacing, thick, offset, rail=None):
        post = pipe.resize((thick, height), Image.NEAREST)
        bar = pipe.resize((thick, 32), Image.NEAREST).rotate(90, expand=True)

        def run(k):
            for x in range(offset + k, offset + k + PERIOD, spacing):
                canvas.paste(post, (x, top + TOP))
                d.rectangle([x - 1, top - 2 + TOP, x + thick, top + TOP], fill=white)
        thrice(run)
        for x in range(0, width, 32):
            canvas.paste(bar, (x, top + 2 + TOP))
            if rail is not None:
                canvas.paste(bar, (x, rail + TOP))
        d.line([0, top + 1 + TOP, width, top + 1 + TOP], fill=white)

    railing(95, 11, 16, 3, 4)
    # the snow to walk on: the pavement's grain, laid at random
    floor = [(216, 224, 240)] * 5 + [(224, 232, 248)] * 6 + [(232, 240, 248)] * 2
    pens = {1: 105, 5: 114, 2: 122}
    patches = [tiles.picture([[code]], pens, [(216, 224, 240), (224, 232, 248), (232, 240, 248)])
               for code in (0x4386, 0x4387, 0x4396, 0x4397)]
    chosen = [[rng.randrange(4) for _ in range(PERIOD // 8)] for _ in range(14)]
    for row, line in enumerate(chosen):
        for x in range(0, width, 8):
            canvas.paste(patches[line[x // 8 % len(line)]], (x, 144 + TOP + row * 8))
    railing(122, 27, 32, 5, 6, rail=138)
    for i in range(PERIOD // 16):
        y = 145 + rng.randint(-1, 1) + TOP
        thrice(lambda k: d.ellipse([i * 16 + k - 4, y, i * 16 + k + 15, 151 + TOP], fill=(224, 232, 248)))
    return canvas.crop((PERIOD, 0, PERIOD * 2, ROWS * 32))


def drill(bg, left, foot):
    """The drill, up out of the snow, as the owner approved it: its left edge and its foot's line on the map's picture"""
    d = ImageDraw.Draw(bg)
    RAMP=[(10,11,14),(22,24,29),(34,37,44),(46,50,58),(59,64,73),(73,79,89),(88,95,106),(106,113,125),
          (128,135,147),(156,163,174),(194,200,208),(236,238,242)]    # gun metal
    BAYER=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.0
    W0,H0=80,124
    img=np.zeros((H0,W0,4),np.uint8)
    def put(x,y,level):
        if 0<=x<W0 and 0<=y<H0:
            i=int(max(0,min(len(RAMP)-1.001,level))+BAYER[y%4,x%4]*0.8)
            img[y,x]=RAMP[min(i,len(RAMP)-1)]+(255,)
    def lit(u):    # u: -1 (left edge) .. 1 (right) round a cylinder; light from the upper left, a faint rim at the right
        nz=math.sqrt(max(0,1-u*u))
        l=max(0,-0.55*u+0.75*nz)
        spec=math.exp(-((u+0.45)/0.11)**2)*3.2
        rim=math.exp(-((u-0.82)/0.08)**2)*2.2
        return 1.2+l*6.0+spec+rim
    rng=random.Random(11)
    cx=40
    def span(y,half,fn):
        for x in range(int(cx-half),int(cx+half)+1):
            u=(x-cx)/(half+0.5); put(x,y,fn(u,x,y))
    # the cap: a cone with a slight swell, plated
    for y in range(2,40):
        t=(y-2)/37; half=2+30*(t**0.85)
        def flute(u,x,y):    # a spiral groove winding up the bit: dark in the cut, its lower lip catching the light
            a=math.asin(max(-1,min(1,u)))
            k=(y+a*5.5)%10.0
            v=lit(u)
            if k<2.0: return v-3.6
            if k<3.2: return v+2.0
            return v+(0.4 if k<6 else -0.4)
        span(y,half,flute)
    for y in range(0,6): span(y,1+y//3,lambda u,x,y: lit(u)+1)    # its point
    # the collar: an overhanging ring with deep slots
    for y in range(40,52):
        def ring(u,x,y):
            v=lit(u)
            if y in (40,51): return 0.5
            if y==41: return v+2.5
            a=math.asin(max(-1,min(1,u)))
            if 43<=y<=48 and math.sin(a*17)>0.35: return v-5
            if 43<=y<=48 and math.sin(a*17)>0.0: return v+1
            return v
        span(y,35,ring)
    # the barrel
    for y in range(52,116):
        def barrel(u,x,y):
            v=lit(u)*0.92
            if y<55: v-=3.0          # the collar's shadow
            if y in (99,): v-=2.5
            if y in (100,): v+=1.0
            if rng.random()<0.035: v-=1.2
            return v
        span(y,30,barrel)
    for x,y in ((13,60),(13,76),(13,92),(13,108),(67,60),(67,76),(67,92),(67,108),(20,106),(60,106)):
        put(x,y,10); put(x+1,y,6); put(x,y+1,3); put(x+1,y+1,1)
    # the arch: a raised frame, then the dark within, its floor catching a little light
    def arch(y,half,top):
        if y<top+half: 
            dy=top+half-y; return math.sqrt(max(0,half*half-dy*dy))
        return half
    for y in range(58,116):
        for half,top,kind in ((21,58,'frame'),(16,63,'hole')):
            if y<top: continue
            w=arch(y,half,top)
            for x in range(int(cx-w),int(cx+w)+1):
                if kind=='frame':
                    edge=abs(x-cx)>w-1.2 or y<top+1.5
                    put(x,y,1 if edge else (9.5 if x<cx-10 else 7.5 if x<cx+6 else 4.5))
                else:
                    depth=(x-(cx-w))
                    put(x,y,(2.5-depth*0.5 if depth<4 else 0)+(max(0,y-108)*0.35))
    for y in range(64,116):    # inner edge of the frame, lit on the right side of the hole
        w=arch(y,16,63); put(int(cx+w),y,6.5); put(int(cx-w)-1,y,1)
    # outline
    a_=img[:,:,3]>0
    edge=a_&~(np.roll(a_,1,0)&np.roll(a_,-1,0)&np.roll(a_,1,1)&np.roll(a_,-1,1))
    img[edge]=(8,8,16,255)
    p=Image.fromarray(img,'RGBA')
    x0=left
    d.ellipse([x0-6,foot-14,x0+W0+6,foot+4],fill=(176,192,224))    # its shadow in the snow
    bg.paste(p,(x0,foot-H0+2),p)
    # the snow it broke up through: jagged slabs heaped round the foot, open in front of the door
    def slab(x,y,w,h,tilt):
        pts=[(x,y+2),(x+w*0.25+tilt,y-h),(x+w*0.7+tilt,y-h*0.7),(x+w,y+1),(x+w*0.7,y+4),(x+w*0.2,y+4)]
        d.polygon(pts,fill=(208,224,240),outline=(120,144,184))
        d.polygon([pts[0],pts[1],(x+w*0.45,y),(x+w*0.2,y+2)],fill=white)
        d.line([pts[1],pts[2]],fill=white)
    for x,y,w,h,t in ((x0-10,foot-6,18,9,-3),(x0+1,foot-2,19,12,-2),(x0+16,foot+1,12,5,-1),(x0+52,foot+1,13,5,1),
                      (x0+62,foot-2,19,12,2),(x0+75,foot-6,17,8,3)):
        slab(x,y,w,h,t)
    for _ in range(26):
        x=x0+rng.randint(-14,W0+12); y=foot+rng.randint(0,9)
        if x0+24<x<x0+56 and y<foot+5: continue
        d.rectangle([x,y,x+rng.randint(1,3),y+1],fill=white); d.point((x+1,y+2),fill=(136,160,200))


def end_wall(tiles, bg):
    """The corridor's end: the street's bricks, snow along the edge (the game's own wall stands on this line)"""
    bricks = tiles.picture([row_of(0x4028, 2), [0x4000, 0x400D]], BRICK_PENS, BRICK)
    wall = Image.new("RGB", bg.size)
    for y in range(0, wall.height, bricks.height):
        for x in range(0, wall.width, bricks.width):
            wall.paste(bricks, (x, y))
    edge = [(WALL_X, 0), (WALL_X, 144 + TOP), (WALL_X + bg.height - 144 - TOP, bg.height)]
    mask = Image.new("L", bg.size, 0)
    ImageDraw.Draw(mask).polygon(edge + [(bg.width, bg.height), (bg.width, 0)], fill=255)
    bg.paste(wall, (0, 0), mask)
    d = ImageDraw.Draw(bg)
    d.line(edge, fill=STONE_DARK, width=4)
    d.line([(x - 3, y) for x, y in edge], fill=white, width=3)


def distance(a, b):
    return sum((x - y) ** 2 for x, y in zip(a, b))


def shrink(counts, limit):
    """The closest colours put together, the rarer into the commoner, until 'limit' are left: (counts, what became what)"""
    counts, became = dict(counts), {}
    while len(counts) > limit:
        order = sorted(counts)
        _, gone, kept = min((distance(a, b) * min(counts[a], counts[b]), a if counts[a] <= counts[b] else b,
                             b if counts[a] <= counts[b] else a) for i, a in enumerate(order) for b in order[i + 1:])
        counts[kept] += counts.pop(gone)
        became[gone] = kept
    return counts, became


def hole(block_pair, opened):
    """A hole in two blocks of floor: a hollow of snow over it, or open and black"""
    d = ImageDraw.Draw(block_pair)
    if opened:
        d.ellipse([11, 9, 52, 23], fill=(128, 152, 192))
        d.ellipse([13, 11, 50, 22], fill=(8, 8, 16))
        d.arc([13, 11, 50, 22], 20, 160, fill=(80, 96, 136), width=2)
        d.arc([11, 9, 52, 24], 20, 160, fill=white)
    else:
        d.ellipse([12, 10, 51, 22], fill=(200, 216, 240))
        d.arc([12, 10, 51, 22], 185, 355, fill=(152, 176, 216), width=2)
        d.arc([12, 10, 51, 23], 20, 160, fill=white)
    return block_pair


def reduce(blocks):
    """A palette of 16 colours at most for each block, 8 in all at most: (the palettes, each block's, its pens).
    Blocks are put in one group two at a time, those with the fewest colours between them first"""
    def count(block):
        colours, many = np.unique(block.reshape(-1, 3), axis=0, return_counts=True)
        return {tuple(int(v) for v in c): int(n) for c, n in zip(colours, many)}

    groups = [([n], shrink(count(block), 16)[0]) for n, block in enumerate(blocks)]
    while len(groups) > MAX_PALETTES:
        def cost(pair):
            a, b = groups[pair[0]][1], groups[pair[1]][1]
            over = max(len(set(a) | set(b)) - 16, 0)
            return over, len(set(a) | set(b)) - max(len(a), len(b)), len(set(a) | set(b))

        first, second = min(((i, j) for i in range(len(groups)) for j in range(i + 1, len(groups))), key=cost)
        members, colours = groups.pop(second)
        merged = dict(groups[first][1])
        for colour, many in colours.items():
            merged[colour] = merged.get(colour, 0) + many
        groups[first] = (groups[first][0] + members, shrink(merged, 16)[0])

    palettes = [sorted(colours) for _, colours in groups]
    chosen, pens = [0] * len(blocks), [None] * len(blocks)
    for p, (members, _) in enumerate(groups):
        for n in members:
            chosen[n] = p
            pens[n] = np.array([[min(range(len(palettes[p])), key=lambda i: distance(palettes[p][i], tuple(int(v) for v in c)))
                                 for c in row] for row in blocks[n]])
    return palettes, chosen, pens


def tile_bytes(pens):
    """An 8x8 tile as the board keeps it: 8 rows of 4 bytes, byte p the bit plane p, the leftmost pixel bit 7"""
    return [sum(((int(pens[y][x]) >> p) & 1) << (7 - x) for x in range(8)) for y in range(8) for p in range(4)]


def build(assets):
    """(palettes, each block's palette, its pens, the map, the picture the map is of)"""
    tiles = Tiles(assets)
    strip = scene(tiles)
    bg = Image.new("RGB", (COLS * 32, ROWS * 32))
    for x in range(0, bg.width, PERIOD):
        bg.paste(strip, (x, 0))
    drill(bg, DRILL_LEFT, 160 + TOP)
    end_wall(tiles, bg)
    picture = np.array(bg) >> 3    # (the board's 5 bits a channel)

    blocks, known, layout = [], {}, []
    for row in range(ROWS):
        y = (ROWS - 1 - row) * 32
        for col in range(COLS):
            block = picture[y:y + 32, col * 32:col * 32 + 32]
            key = block.tobytes()
            if key not in known:
                known[key] = len(blocks)
                blocks.append(block.copy())
            layout.append(known[key])
    # the holes' blocks, over the floor where one can be: [row][covered, open][left, right]
    holes = []
    for row in HOLE_ROWS:
        y, x = (ROWS - 1 - row) * 32, HOLE_PHASE * 32
        for opened in (False, True):
            pair = np.array(hole(bg.crop((x, y, x + 64, y + 32)), opened)) >> 3
            for half in (pair[:, :32], pair[:, 32:]):
                holes.append(len(blocks))
                blocks.append(half.copy())
    if len(blocks) > MAX_BLOCKS:
        raise SystemExit(f"the park is {len(blocks)} blocks, {MAX_BLOCKS} at most")
    palettes, chosen, pens = reduce(blocks)
    return palettes, chosen, pens, layout, bg, holes


def write(out, palettes, chosen, pens, layout, bg, holes):
    os.makedirs(out, exist_ok=True)

    def numbers(values):
        return ", ".join(str(int(v)) for v in values)

    lines = ["/* Generated by tools/make_park_art.py from the owner's tiles: never committed */", "",
             f"#define PARK_BLOCKS    {len(pens)}u", f"#define PARK_PALETTES  {len(palettes)}u", "",
             "static const uint16_t park_palettes[PARK_PALETTES][16] = {"]
    for palette in palettes:    # (xBGR 555)
        lines.append("\t{ " + numbers([r | g << 5 | b << 10 for r, g, b in palette] + [0] * (16 - len(palette))) + " },")
    lines += ["};", "", "static const uint8_t park_colours[PARK_BLOCKS] = { " + numbers(chosen) + " };", "",
              "static const uint8_t park_tiles[PARK_BLOCKS * 16u * 32u] = {"]
    for block in pens:
        for ty in range(4):
            for tx in range(4):
                lines.append("\t" + numbers(tile_bytes(block[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])) + ",")
    lines += ["};", "", "/* row 0 the bottom */", f"static const uint8_t park_layout[{ROWS}u * {COLS}u] = {{"]
    for row in range(ROWS):
        lines.append("\t" + numbers(layout[row * COLS:(row + 1) * COLS]) + ",")
    lines += ["};", "", "/* the holes' blocks: floor row 1 then 2, covered then open, left then right */",
              f"#define PARK_HOLE_PHASE  {HOLE_PHASE}",
              "static const uint8_t park_holes[2][2][2] = {"]
    for row in range(2):
        lines.append("\t{ { " + numbers(holes[row * 4:row * 4 + 2]) + " }, { " + numbers(holes[row * 4 + 2:row * 4 + 4]) + " } },")
    lines.append("};")
    with open(os.path.join(out, "park_art.h"), "w") as header:
        header.write("\n".join(lines) + "\n")
    shown = sorted({tuple(v << 3 | v >> 2 for v in colour) for palette in palettes for colour in palette})
    with open(os.path.join(out, "park_colours.json"), "w") as colours:    # (for tests/custom/check_stage.py)
        json.dump(shown, colours)
    with open(os.path.join(out, "park_holes.json"), "w") as found:
        json.dump(holes, found)
    # the whole map as the board shows it, for the same test
    colour = np.array([[c for c in palette] + [(0, 0, 0)] * (16 - len(palette)) for palette in palettes], np.uint8)
    picture = np.zeros((ROWS * 32, COLS * 32, 3), np.uint8)
    for n, block in enumerate(layout):
        y, x = (ROWS - 1 - n // COLS) * 32, n % COLS * 32
        rgb = colour[chosen[block]][pens[block]]
        picture[y:y + 32, x:x + 32] = rgb << 3 | rgb >> 2
    Image.fromarray(picture).save(os.path.join(out, "park_map.png"))
    sheet = np.zeros((32, 32 * len(holes), 3), np.uint8)
    for n, block in enumerate(holes):
        rgb = colour[chosen[block]][pens[block]]
        sheet[:, n * 32:n * 32 + 32] = rgb << 3 | rgb >> 2
    Image.fromarray(sheet).save(os.path.join(out, "park_holes.png"))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--assets", help="the extracted assets; left out, a plain park")
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    built = build(args.assets)
    write(args.out, *built)
    print(f"the park: {len(built[2])} blocks, {len(built[0])} palettes")


if __name__ == "__main__":
    main()
