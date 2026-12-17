#!/usr/bin/env python3
"""Placeholder art generator for TMNT port.

Creates placeholder sprites and backgrounds using Pillow.
Does not read from any assets directory - generates everything from scratch.

CLI:
    make_placeholder_art.py --out DIR

Outputs for Snow Park (Tora):
- 64x64 RGBA PNGs with transparent background: tora_idle, tora_walk_a, tora_walk_b,
  tora_leap, tora_breath, tora_hurt, tora_down, tora_puff.

Outputs for Dojo (Shogun):
- Seven 64x64 RGBA PNGs: shogun_idle, shogun_walk_a, shogun_walk_b,
  shogun_charge, shogun_slash, shogun_hurt, shogun_down.
  Metal grey and red palette (recognizably not Tora's).

Outputs for both stages' backgrounds:
- snow_blocks, dojo_blocks: 32 pixels wide, one fully opaque 32x32 block under
  another, in the order of the enums in custom/stages/*_map.h; <= 15 colours each.

All images within the packer's limits: <= 15 colours total for sprites,
index 0 transparent for sprites with RGBA mode, 16x16 aligned tiles.
Output is identical run to run.

--self-test generates into a temporary directory and checks sizes, colour counts
and that PNGs differ.
"""

import sys
import os
import argparse
import tempfile
from PIL import Image, ImageDraw


# ---------------------------------------------------------------------------
# Palette definitions - using tuples directly
# ---------------------------------------------------------------------------

# Shogun sprite colors - metal grey and red for the Shredder suit - RGB only
SHOGUN_METAL_GREY_DARK = (60, 70, 80)    # dark metallic armor
SHOGUN_METAL_GREY_LIGHT = (140, 145, 155)   # light metallic armor
SHOGUN_MUSCLE_GOLD = (220, 180, 130)      # muscle highlights
SHOGUN_EYE_GLARE = (255, 255, 200)        # red eye with gold glare
SHOGUN_MOUTH_RED = (180, 40, 40)          # red mouth
SHOGUN_MASK_BLACK = (30, 30, 35)          # black mask outline
SHOGUN_HANEBI_RED = (220, 40, 40)         # red hanebi stripe


# ---------------------------------------------------------------------------
# Drawing helpers - using literal RGBA colors
# ---------------------------------------------------------------------------

def draw_shogun_head(draw: ImageDraw.Draw, head_x: int, head_y: int) -> None:
    """Draw Shogun's metallic helmet/head with mask."""
    # Main helmet (metallic grey)
    draw.ellipse([head_x - 20, head_y - 18, head_x + 20, head_y + 18], fill=SHOGUN_METAL_GREY_LIGHT)

    # Darker metallic overlay for depth
    draw.ellipse([head_x - 18, head_y - 16, head_x + 18, head_y + 16], fill=SHOGUN_METAL_GREY_DARK)

    # Black mask outline (the distinctive eye slit mask)
    left_slit = [head_x - 12, head_y + 4, head_x + 2, head_y + 8]
    right_slit = [head_x + 2, head_y + 4, head_x + 14, head_y + 8]
    draw.polygon(left_slit, fill=SHOGUN_MASK_BLACK)
    draw.polygon(right_slit, fill=SHOGUN_MASK_BLACK)

    # Red eye inside left slit
    draw.ellipse([head_x - 6, head_y + 6, head_x + 4, head_y + 10], fill=SHOGUN_EYE_GLARE)
    draw.polygon([[head_x - 3, head_y + 7], [head_x - 2, head_y + 8]], fill=(255, 50, 50))

    # Red eye inside right slit
    draw.ellipse([head_x + 4, head_y + 6, head_x + 12, head_y + 10], fill=SHOGUN_EYE_GLARE)
    draw.polygon([[head_x + 8, head_y + 7], [head_x + 9, head_y + 8]], fill=(255, 50, 50))

    # Mouth (red)
    draw.ellipse([head_x - 4, head_y + 16, head_x + 4, head_y + 22], fill=SHOGUN_MOUTH_RED)


def draw_shogun_body(draw: ImageDraw.Draw, body_left: int, body_top: int, body_width: int = 56) -> None:
    """Draw Shogun's metallic body with hanebi stripes."""
    # Main armor plate (metallic grey)
    draw.rectangle([body_left, body_top, body_left + body_width, body_top + 18], fill=SHOGUN_METAL_GREY_LIGHT)

    # Darker armored sections for depth
    draw.rectangle([body_left + 4, body_top + 4, body_left + body_width - 4, body_top + 12], fill=SHOGUN_METAL_GREY_DARK)

    # Red hanebi stripe (traditional Japanese decorative pattern)
    stripe_height = 6
    for i in range(2):
        y = body_top + 8 + i * stripe_height
        draw.rectangle([body_left + 10, y, body_left + body_width - 20, y + stripe_height], fill=SHOGUN_HANEBI_RED)

    # Muscle highlights (gold/metallic bronze)
    for x in range(body_left, body_left + body_width, 8):
        draw.rectangle([x, body_top + 14, x + 3, body_top + 16], fill=SHOGUN_MUSCLE_GOLD)


def draw_shogun_arms(draw: ImageDraw.Draw, arm_start_x: int, arm_y: int, up: bool = False) -> None:
    """Draw Shogun's metallic arms."""
    if up:
        # Raising arm
        draw.rectangle([arm_start_x - 8, arm_y - 10, arm_start_x + 6, arm_y + 10], fill=SHOGUN_METAL_GREY_DARK)
        draw.polygon([[arm_start_x - 4, arm_y + 12], [arm_start_x + 4, arm_y + 12], [arm_start_x + 8, arm_y + 6]], fill=SHOGUN_HANEBI_RED)
    else:
        # Hanging arm
        draw.rectangle([arm_start_x - 8, arm_y, arm_start_x + 6, arm_y + 14], fill=SHOGUN_METAL_GREY_DARK)


def draw_shogun_paw(draw: ImageDraw.Draw, paw_x: int, paw_y: int) -> None:
    """Draw Shogun's metallic clawed foot."""
    # Main foot (metallic)
    draw.ellipse([paw_x - 10, paw_y - 6, paw_x + 4, paw_y + 6], fill=SHOGUN_METAL_GREY_LIGHT)
    # Claws (dark grey pointing down)
    for dx in [-3, 0]:
        draw.polygon([[paw_x + dx, paw_y + 5], [paw_x + dx - 1, paw_y + 9]], fill=SHOGUN_MASK_BLACK)


def draw_shogun_tail(draw: ImageDraw.Draw, tail_start_x: int, tail_start_y: int) -> None:
    """Draw Shogun's tail (metallic with red tip)."""
    # Main metallic body of tail
    draw.polygon([
        (tail_start_x, tail_start_y),
        (tail_start_x + 8, tail_start_y - 6),
        (tail_start_x + 14, tail_start_y - 10),
        (tail_start_x + 20, tail_start_y - 14),
    ], fill=SHOGUN_METAL_GREY_LIGHT)

    # Red hanebi stripe on tail
    draw.polygon([
        (tail_start_x + 5, tail_start_y - 5),
        (tail_start_x + 17, tail_start_y - 12),
    ], fill=SHOGUN_HANEBI_RED)


# ---------------------------------------------------------------------------
# The Snow Park's boss: our own design, a walrus bruiser in a padded blue vest and white snow trousers, facing left.
# (The files and names keep the game's "tora".) Each part is a flat shape shaded from the top left and outlined, as the
# arcade's sprites are.
# ---------------------------------------------------------------------------

OUTLINE = (24, 24, 40)
HIDE = ((112, 64, 64), (160, 104, 88), (200, 144, 112))         # dark, mid, light
MUZZLE = (HIDE[1], HIDE[2], (232, 200, 176))
VEST = ((24, 48, 104), (40, 80, 160), (80, 136, 208))
CLOTH = ((168, 192, 224), (232, 240, 248), (255, 255, 255))     # trousers, fur trim, tusks
BOOT = (OUTLINE, (80, 56, 48), HIDE[0])
GOLD = ((168, 112, 40), (232, 184, 72), (248, 232, 144))


def part(img, shape, points, ramp, width=0):
    """One shaded, outlined part: 'shape' is ellipse, polygon or line (a limb of 'width')"""
    mask = Image.new("L", img.size, 0)
    draw = ImageDraw.Draw(mask)
    if shape == "ellipse":
        draw.ellipse(points, fill=255)
    elif shape == "polygon":
        draw.polygon(points, fill=255)
    else:
        draw.line(points, fill=255, width=width, joint="curve")
        for x, y in (points[0], points[-1]):
            draw.ellipse([x - width // 2, y - width // 2, x + width // 2, y + width // 2], fill=255)

    def inside(x, y):
        return 0 <= x < img.width and 0 <= y < img.height and mask.getpixel((x, y)) > 0

    for y in range(img.height):
        for x in range(img.width):
            if not inside(x, y):
                continue
            if not (inside(x - 1, y) and inside(x + 1, y) and inside(x, y - 1) and inside(x, y + 1)):
                colour = OUTLINE
            elif not inside(x + 3, y + 3):
                colour = ramp[0]
            elif not inside(x - 3, y - 3):
                colour = ramp[2]
            else:
                colour = ramp[1]
            img.putpixel((x, y), colour + (255,))


def brute_head(img, x, y, eyes):
    """The head about (x, y): skull, brow, muzzle, whiskers, tusks"""
    part(img, "ellipse", [x - 10, y - 11, x + 11, y + 9], HIDE)
    draw = ImageDraw.Draw(img)
    for ex in (x - 6, x + 1):
        if eyes == "open":
            draw.rectangle([ex, y - 4, ex + 2, y - 2], fill=CLOTH[2])
            draw.point((ex, y - 3), fill=OUTLINE)
        else:
            draw.line([ex, y - 3, ex + 3, y - 2], fill=OUTLINE)
    draw.line([x - 8, y - 7, x + 5, y - 5], fill=OUTLINE, width=2)
    part(img, "polygon", [(x - 8, y + 4), (x - 5, y + 4), (x - 8, y + 18), (x - 10, y + 17)], CLOTH)
    part(img, "polygon", [(x + 1, y + 4), (x + 4, y + 4), (x + 1, y + 18), (x - 1, y + 17)], CLOTH)
    part(img, "ellipse", [x - 14, y - 1, x - 2, y + 9], MUZZLE)
    part(img, "ellipse", [x - 5, y - 1, x + 7, y + 9], MUZZLE)
    draw = ImageDraw.Draw(img)
    draw.rectangle([x - 6, y - 1, x - 3, y + 1], fill=OUTLINE)
    for dx in (-11, -8, -1, 2):
        draw.point((x + dx, y + 4), fill=HIDE[0])
        draw.point((x + dx + 1, y + 6), fill=HIDE[0])


def brute(head=(27, 15), back_arm=((40, 26), (50, 34), (48, 45)), front_arm=((24, 27), (14, 35), (13, 45)),
          back_leg=((38, 45), (43, 58)), front_leg=((28, 45), (21, 58)), eyes="open", hips=0):
    """A standing pose: arms as shoulder, elbow, fist; legs as hip, foot"""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))

    def arm(points):
        part(img, "line", list(points), HIDE, width=10)
        x, y = points[-1]
        part(img, "ellipse", [x - 6, y - 5, x + 6, y + 7], HIDE)

    def leg(points):
        part(img, "line", list(points), CLOTH, width=11)
        x, y = points[-1]
        part(img, "polygon", [(x - 9, y + 5), (x - 8, y), (x - 3, y - 4), (x + 5, y - 3), (x + 6, y + 5)], BOOT)

    arm(back_arm)
    leg(back_leg)
    leg(front_leg)
    part(img, "polygon", [(21, 22 + hips), (45, 21 + hips), (47, 33 + hips), (42, 46 + hips), (25, 46 + hips),
                          (19, 33 + hips)], VEST)
    draw = ImageDraw.Draw(img)
    draw.line([32, 24 + hips, 32, 41 + hips], fill=OUTLINE)
    for y in (31, 37):
        draw.line([22, y + hips, 43, y + hips], fill=VEST[0])
    part(img, "polygon", [(24, 42 + hips), (43, 42 + hips), (43, 47 + hips), (24, 47 + hips)], BOOT)
    part(img, "polygon", [(30, 42 + hips), (36, 42 + hips), (36, 48 + hips), (30, 48 + hips)], GOLD)
    part(img, "ellipse", [18, 18 + hips, 46, 29 + hips], CLOTH)
    arm(front_arm)
    brute_head(img, head[0], head[1] + hips, eyes)    # (over the arm: the tusks are what he is)
    return img


def create_tora_idle() -> Image.Image:
    return brute()


def create_tora_walk_a() -> Image.Image:
    return brute(head=(26, 16), back_arm=((40, 26), (48, 35), (41, 44)), front_arm=((24, 27), (15, 34), (10, 41)),
                 back_leg=((38, 45), (47, 57)), front_leg=((28, 45), (17, 58)))


def create_tora_walk_b() -> Image.Image:
    return brute(head=(27, 15), back_arm=((40, 26), (51, 33), (52, 43)), front_arm=((24, 27), (18, 37), (22, 46)),
                 back_leg=((36, 45), (31, 58)), front_leg=((30, 45), (36, 55)))


def create_tora_leap() -> Image.Image:
    """The catch: both arms raised over the head for the ball"""
    return brute(head=(30, 18), back_arm=((42, 26), (52, 17), (44, 7)), front_arm=((22, 26), (10, 18), (17, 7)),
                 back_leg=((38, 45), (46, 58)), front_leg=((28, 45), (19, 58)))


def create_tora_breath() -> Image.Image:
    """The swipe, and the throw: the front arm flung out ahead, leaning in"""
    return brute(head=(24, 18), back_arm=((41, 26), (52, 27), (55, 17)), front_arm=((23, 29), (14, 30), (7, 32)),
                 back_leg=((39, 45), (50, 57)), front_leg=((27, 45), (18, 58)))


def create_tora_hurt() -> Image.Image:
    return brute(head=(35, 16), back_arm=((42, 28), (52, 24), (55, 14)), front_arm=((24, 28), (13, 26), (10, 16)),
                 back_leg=((38, 46), (46, 58)), front_leg=((28, 46), (27, 57)), eyes="shut", hips=2)


def create_tora_down() -> Image.Image:
    """Defeated: on his back, head to the left"""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    part(img, "line", [(38, 52), (50, 47), (56, 56)], CLOTH, width=11)
    part(img, "line", [(38, 56), (55, 57)], CLOTH, width=11)
    part(img, "ellipse", [52, 49, 63, 63], BOOT)
    part(img, "ellipse", [18, 40, 46, 62], VEST)
    part(img, "polygon", [(37, 44), (42, 45), (42, 61), (37, 62)], BOOT)
    part(img, "ellipse", [15, 41, 26, 62], CLOTH)
    brute_head(img, 14, 46, "shut")
    part(img, "line", [(28, 56), (36, 60), (46, 60)], HIDE, width=7)
    return img


def create_tora_puff() -> Image.Image:
    """The ball of ice: a faceted boulder resting on the picture's bottom (its height in the game)"""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    part(img, "polygon", [(24, 32), (38, 31), (47, 39), (48, 53), (40, 62), (25, 63), (16, 54), (15, 41)], CLOTH)
    draw = ImageDraw.Draw(img)
    draw.polygon([(36, 45), (46, 41), (46, 52), (40, 56)], fill=CLOTH[0])
    draw.polygon([(19, 50), (29, 53), (27, 60), (21, 56)], fill=CLOTH[0])
    draw.polygon([(22, 37), (32, 34), (29, 42), (22, 44)], fill=CLOTH[2])
    for a, b in (((29, 42), (36, 45)), ((36, 45), (40, 56)), ((29, 42), (29, 53)), ((29, 53), (40, 56)),
                 ((32, 34), (36, 45))):
        draw.line([a, b], fill=VEST[2])
    return img


# ---------------------------------------------------------------------------
# Sprite generators for Shogun (Dojo boss)
# ---------------------------------------------------------------------------

def create_shogun_idle() -> Image.Image:
    """Create shogun_idle - standing idle pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head with mask
    head_x = 32
    head_y = 28
    draw_shogun_head(draw, head_x, head_y)

    # Body (metallic armor)
    body_left = head_x - 18
    draw_shogun_body(draw, body_left, head_y + 20)

    # Arms hanging down
    left_arm_x = head_x - 16
    right_arm_x = head_x + 14
    draw_shogun_arms(draw, left_arm_x, head_y + 22)
    draw_shogun_arms(draw, right_arm_x, head_y + 22)

    # Feet/claws at bottom
    draw_shogun_paw(draw, head_x - 18, 56)
    draw_shogun_paw(draw, head_x + 6, 56)

    # Tail extending to the right
    tail_start_x = head_x + 20
    tail_start_y = head_y + 16
    draw_shogun_tail(draw, tail_start_x, tail_start_y)

    return img


def create_shogun_walk_a() -> Image.Image:
    """Create shogun_walk_a - walking pose (left leg forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_y = 28

    # Head shifted right for walking
    head_x = 32 + 12
    draw_shogun_head(draw, head_x, head_y)

    # Body leaning forward
    body_left = head_x - 14
    draw_shogun_body(draw, body_left, head_y + 20, body_width=52)

    # Arms in walking position (slightly forward)
    left_arm_x = head_x - 12
    right_arm_x = head_x + 18
    draw_shogun_arms(draw, left_arm_x, head_y + 22)
    draw_shogun_arms(draw, right_arm_x, head_y + 22)

    # Legs in walking stride - left leg forward
    left_paw = (head_x - 18, 56)
    right_paw = (head_x + 8, 56)
    draw_shogun_paw(draw, left_paw[0], left_paw[1])
    draw_shogun_paw(draw, right_paw[0], right_paw[1])

    # Tail following the motion
    tail_points = [
        (head_x + 18, head_y + 18),
        (head_x + 24, head_y + 14),
        (head_x + 30, head_y + 10),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_LIGHT)

    return img


def create_shogun_walk_b() -> Image.Image:
    """Create shogun_walk_b - walking pose (right leg forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_y = 28

    # Head shifted left for walking
    head_x = 32 - 12
    draw_shogun_head(draw, head_x, head_y)

    # Body leaning forward opposite direction
    body_left = head_x - 16
    draw_shogun_body(draw, body_left, head_y + 20, body_width=54)

    # Arms in walking position
    left_arm_x = head_x - 18
    right_arm_x = head_x + 14
    draw_shogun_arms(draw, left_arm_x, head_y + 22)
    draw_shogun_arms(draw, right_arm_x, head_y + 22)

    # Legs in walking stride - right leg forward
    left_paw = (head_x - 16, 56)
    right_paw = (head_x + 8, 56)
    draw_shogun_paw(draw, left_paw[0], left_paw[1])
    draw_shogun_paw(draw, right_paw[0], right_paw[1])

    # Tail following the motion opposite direction
    tail_points = [
        (head_x + 14, head_y + 18),
        (head_x + 12, head_y + 16),
        (head_x + 10, head_y + 14),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_LIGHT)

    return img


def create_shogun_charge() -> Image.Image:
    """Create shogun_charge - charging pose (lunging forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head tilted forward in charge
    head_x = 32 + 16
    head_y = 28 - 6
    draw_shogun_head(draw, head_x, head_y)

    # Body angled forward aggressively
    body_left = head_x - 16
    draw_shogun_body(draw, body_left, head_y + 20)

    # Arms extended forward in charging stance
    left_arm_x = head_x - 8
    right_arm_x = head_x + 4
    draw_shogun_arms(draw, left_arm_x, head_y + 22, up=True)
    draw_shogun_arms(draw, right_arm_x, head_y + 22, up=True)

    # Legs extended in lunge - charging forward
    left_paw = (head_x - 14, 56)
    right_paw = (head_x + 8, 50)  # Right leg raised for charge
    draw_shogun_paw(draw, left_paw[0], left_paw[1])

    # Tail extended back for balance
    tail_points = [
        (head_x - 24, head_y + 20),
        (head_x - 28, head_y + 16),
        (head_x - 32, head_y + 12),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_LIGHT)

    return img


def create_shogun_slash() -> Image.Image:
    """Create shogun_slash - slashing pose (mid-swing)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head with mask in slash position
    head_x = 32 + 8
    head_y = 32
    draw_shogun_head(draw, head_x, head_y)

    # Body twisted for the slash attack
    body_left = head_x - 14
    draw_shogun_body(draw, body_left, head_y + 20)

    # Arms extended for slash - one arm raised with weapon implied
    left_arm_x = head_x - 6
    right_arm_x = head_x + 2
    draw_shogun_arms(draw, left_arm_x, head_y + 24, up=True)
    draw_shogun_arms(draw, right_arm_x, head_y + 26)

    # Red hanebi stripe emphasized on raised arm (representing weapon/attack arc)
    draw.rectangle([left_arm_x - 2, head_y + 10, left_arm_x + 8, head_y + 16], fill=SHOGUN_HANEBI_RED)

    # Legs braced for the slash
    left_paw = (head_x - 16, 56)
    right_paw = (head_x + 8, 56)
    draw_shogun_paw(draw, left_paw[0], left_paw[1])
    draw_shogun_paw(draw, right_paw[0], right_paw[1])

    # Tail angled for the attack pose
    tail_points = [
        (head_x + 6, head_y + 22),
        (head_x + 4, head_y + 20),
        (head_x + 2, head_y + 18),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_LIGHT)

    return img


def create_shogun_hurt() -> Image.Image:
    """Create shogun_hurt - hurt reaction pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head with mask recoiling from damage
    head_x = 28
    head_y = 30
    draw_shogun_head(draw, head_x, head_y)

    # Body hunched from impact
    body_left = head_x - 16
    draw_shogun_body(draw, body_left, head_y + 20, body_width=48)

    # Arms raised defensively or clutching injury
    left_arm_x = head_x - 10
    right_arm_x = head_x + 6
    draw_shogun_arms(draw, left_arm_x, head_y + 22, up=True)
    draw_shogun_arms(draw, right_arm_x, head_y + 24, up=True)

    # Feet braced but one slightly lifted from impact
    left_paw = (head_x - 14, 56)
    right_paw = (head_x + 6, 54)  # Slightly lifted
    draw_shogun_paw(draw, left_paw[0], left_paw[1])

    # Tail curled in reaction to pain
    tail_points = [
        (head_x + 4, head_y + 18),
        (head_x + 2, head_y + 16),
        (head_x - 2, head_y + 14),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_LIGHT)

    return img


def create_shogun_down() -> Image.Image:
    """Create shogun_down - defeated/lying down pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head tilted to side in defeat
    head_x = 24
    head_y = 32
    draw_shogun_head(draw, head_x, head_y)

    # Body lying on ground
    body_left = head_x - 10
    body_top = head_y + 16
    draw.rectangle([body_left, body_top, body_left + 44, 64], fill=SHOGUN_METAL_GREY_DARK)
    draw.rectangle([head_x - 8, body_top + 10, head_x + 12, 64], fill=SHOGUN_HANEBI_RED)

    # Arms relaxed beside body
    left_arm_x = head_x - 10
    right_arm_x = head_x + 10
    draw.rectangle([left_arm_x - 8, body_top + 12, left_arm_x + 6, 64], fill=SHOGUN_METAL_GREY_DARK)
    draw.rectangle([right_arm_x - 8, body_top + 12, right_arm_x + 6, 64], fill=SHOGUN_METAL_GREY_DARK)

    # Legs extended
    left_paw = (head_x - 6, 58)
    right_paw = (head_x + 6, 58)
    draw_shogun_paw(draw, left_paw[0], left_paw[1])
    draw_shogun_paw(draw, right_paw[0], right_paw[1])

    # Tail lying alongside body
    tail_points = [
        (head_x + 8, head_y + 20),
        (head_x + 4, head_y + 18),
        (head_x - 4, head_y + 16),
    ]
    draw.polygon(tail_points, fill=SHOGUN_METAL_GREY_DARK)

    return img


# ---------------------------------------------------------------------------
# Stage backgrounds: 32x32 blocks, one sheet a stage, in the order of the enums in custom/stages/*_map.h.
# Our own shapes. Each stage's blocks share one palette of at most 15 colours; every pixel is opaque.
# ---------------------------------------------------------------------------

# the side walls' floor edges run at 45 degrees where the game's walls are: this far into their block (measured)
RIGHT_EDGE = 10

SNOW = {"night": (16, 16, 32), "stone_dark": (32, 72, 88), "stone": (64, 120, 136), "stone_lit": (112, 176, 184),
        "ice": (168, 224, 232), "snow": (232, 240, 248), "snow_mid": (192, 212, 232), "snow_dark": (144, 168, 200),
        "leaf_dark": (24, 56, 48), "leaf": (48, 104, 72), "iron": (48, 48, 64), "iron_lit": (128, 144, 168),
        "wood": (152, 96, 56), "red": (176, 48, 48), "gold": (232, 184, 72)}
DOJO = {"wall": (64, 80, 104), "wall_dark": (40, 48, 72), "line": (112, 136, 160), "beam": (96, 56, 40),
        "beam_lit": (136, 88, 56), "mat": (168, 160, 104), "mat_dark": (136, 128, 80), "edge": (48, 40, 32),
        "paper": (232, 224, 200), "wood": (120, 72, 40), "red": (176, 40, 40), "gold": (232, 184, 72),
        "glow": (96, 232, 216), "black": (16, 16, 24)}


def canvas(width, height, colour):
    img = Image.new("RGBA", (width, height), colour + (255,))
    draw = ImageDraw.Draw(img)
    draw.fontmode = "1"
    return img, draw


def cut(img):
    """An object's picture as its blocks, row by row from the top left"""
    return [img.crop((x, y, x + 32, y + 32)) for y in range(0, img.height, 32) for x in range(0, img.width, 32)]


def edge_blocks(floor_block, side_colour, line_colour):
    """A right wall's two floor pieces and a left wall's one: floor on the room's side of a 45 degree line"""
    pieces = []
    for keeps in (lambda x, y: x < y + RIGHT_EDGE, lambda x, y: x < y + RIGHT_EDGE - 32,
                  lambda x, y: x >= 31 - y):
        img = floor_block.copy()
        for y in range(32):
            for x in range(32):
                if not keeps(x, y):
                    img.putpixel((x, y), side_colour + (255,))
                elif not (keeps(x + 2, y) and keeps(x - 2, y)):
                    img.putpixel((x, y), line_colour + (255,))
        pieces.append(img)
    return pieces


def side_edge(behind, side_colour, line_colour):
    """The back wall's corner: what is behind, then the side wall from RIGHT_EDGE on"""
    img = behind.copy()
    draw = ImageDraw.Draw(img)
    draw.rectangle([RIGHT_EDGE, 0, 31, 31], fill=side_colour)
    draw.rectangle([RIGHT_EDGE, 0, RIGHT_EDGE + 1, 31], fill=line_colour)
    return img


def speckle(x, y, n):
    """A fixed scatter, the same every run and repeating each block"""
    return ((x % 32) * 73 + (y % 32) * 151 + (x % 32) * (y % 32) * 37) % n


def scatter(img, box, colour, n):
    for y in range(box[1], box[3] + 1):
        for x in range(box[0], box[2] + 1):
            if speckle(x, y, n) == 0:
                img.putpixel((x, y), colour + (255,))


def snow_blocks():
    """The park of the game's snow stage in the arcade's manner: icicled stone ledges under a night band, a snow-capped
    hedge, an iron railing, speckled snow to walk on, snow beds, a sign, and the drill already up out of the ground"""
    c = SNOW
    sky, draw = canvas(32, 32, c["night"])
    for x, y in ((5, 7), (21, 19), (28, 3)):
        draw.point((x, y), fill=c["snow_dark"])

    def ledge(icicles):
        img, draw = canvas(32, 32, c["night"])
        draw.rectangle([0, 6, 31, 17], fill=c["stone"])
        for x in (0, 16):    # (the stones' joints and lit edges)
            draw.line([x, 7, x, 17], fill=c["stone_dark"])
            draw.line([x + 1, 8, x + 1, 16], fill=c["stone_lit"])
        draw.line([0, 17, 31, 17], fill=c["stone_dark"], width=2)
        scatter(img, (0, 9, 31, 15), c["stone_dark"], 11)
        draw.rectangle([0, 3, 31, 7], fill=c["snow"])
        draw.line([0, 2, 31, 2], fill=c["ice"])
        for x in range(0, 32, 4):
            draw.point((x + 1, 8), fill=c["snow"])
            draw.line([x, 7, x + 2, 7], fill=c["snow_mid"])
        for x, length in icicles:
            draw.polygon([(x, 18), (x + 4, 18), (x + 2, 18 + length)], fill=c["ice"])
            draw.line([x + 1, 18, x + 2, 16 + length], fill=c["snow"])
            draw.line([x + 3, 18, x + 2, 17 + length], fill=c["stone_lit"])
        return img

    ledge_a = ledge(((1, 9), (6, 5), (12, 12), (18, 4), (22, 8), (27, 6)))
    ledge_b = ledge(((2, 4), (8, 11), (13, 6), (19, 9), (26, 13)))

    hedge, draw = canvas(32, 32, c["leaf_dark"])
    for y in range(6, 32, 5):
        for x in range((y // 5) % 2 * 3, 32, 6):
            draw.line([x, y + 2, x + 2, y], fill=c["leaf"], width=2)
            if speckle(x, y, 3) == 0:
                draw.point((x + 2, y), fill=c["snow_mid"])
    for x in range(-4, 32, 8):
        draw.ellipse([x, -3, x + 10, 6 + (x // 8) % 2 * 2], fill=c["snow_mid"])
        draw.ellipse([x + 1, -4, x + 8, 3 + (x // 8) % 2 * 2], fill=c["snow"])

    rail, draw = canvas(32, 32, c["stone_dark"])
    scatter(rail, (0, 0, 31, 24), c["stone"], 5)
    for x in range(2, 32, 8):
        draw.rectangle([x, 8, x + 2, 27], fill=c["iron"])
        draw.line([x, 8, x, 27], fill=c["iron_lit"])
    for y in (7, 19):
        draw.rectangle([0, y, 31, y + 2], fill=c["iron"])
        draw.line([0, y, 31, y], fill=c["iron_lit"])
    draw.line([0, 5, 31, 5], fill=c["snow"], width=2)
    draw.rectangle([0, 26, 31, 31], fill=c["snow_mid"])
    for x in range(0, 32, 8):
        draw.ellipse([x, 23, x + 9, 29], fill=c["snow"])
    draw.line([0, 31, 31, 31], fill=c["snow_dark"])

    ground, draw = canvas(32, 32, c["snow"])
    scatter(ground, (0, 0, 31, 31), c["snow_mid"], 13)
    scatter(ground, (0, 0, 31, 31), c["snow_dark"], 97)
    dip = ground.copy()
    draw = ImageDraw.Draw(dip)
    draw.ellipse([4, 11, 27, 21], fill=c["snow_mid"])
    draw.arc([4, 11, 27, 21], 180, 360, fill=c["snow_dark"], width=2)
    draw.line([9, 19, 22, 19], fill=c["ice"])

    side, draw = canvas(32, 32, c["stone"])
    for row, y in enumerate(range(0, 32, 8)):
        draw.line([0, y, 31, y], fill=c["stone_dark"])
        draw.line([0, y + 1, 31, y + 1], fill=c["stone_lit"])
        x = 8 + row % 2 * 16
        draw.line([x, y, x, y + 7], fill=c["stone_dark"])
    scatter(side, (0, 0, 31, 31), c["stone_dark"], 19)

    def behind(width, height):
        """What stands behind an object whose foot is on the floor's back edge: the rail, the hedge, a ledge, the night"""
        img, _ = canvas(width, height, c["night"])
        layers = (rail, hedge, ledge_a, sky)
        for row in range(height // 32):
            for x in range(0, width, 32):
                img.paste(layers[row], (x, height - 32 * (row + 1)))
        return img

    bed = behind(96, 32)
    draw = ImageDraw.Draw(bed)
    draw.rounded_rectangle([2, 17, 93, 31], radius=6, fill=c["snow_mid"], outline=c["stone_dark"])
    draw.rounded_rectangle([3, 16, 92, 24], radius=4, fill=c["snow"])
    for x in (12, 56):    # (two round bushes, snow on top)
        draw.ellipse([x, 3, x + 27, 22], fill=c["leaf_dark"], outline=c["iron"])
        for y in range(8, 20, 4):
            for lx in range(x + 4 + (y // 4) % 2 * 3, x + 23, 6):
                draw.line([lx, y + 1, lx + 2, y - 1], fill=c["leaf"], width=2)
        draw.chord([x + 4, 3, x + 23, 13], 180, 360, fill=c["snow"])
        for lx in (x + 3, x + 11, x + 19):
            draw.ellipse([lx, 7, lx + 4, 10], fill=c["snow"])

    sign = behind(64, 64)
    draw = ImageDraw.Draw(sign)
    draw.fontmode = "1"    # (no in-between colours)
    for x in (10, 50):
        draw.rectangle([x, 30, x + 4, 61], fill=c["wood"], outline=c["iron"])
    draw.rectangle([3, 6, 60, 38], fill=c["wood"], outline=c["iron"])
    draw.rectangle([6, 9, 57, 35], fill=c["red"], outline=c["gold"])
    draw.text((17, 11), "HOT", fill=c["snow"])
    draw.text((11, 22), "COCOA", fill=c["gold"])
    draw.line([3, 5, 60, 5], fill=c["snow"], width=3)
    for x in (8, 22, 41, 54):
        draw.polygon([(x, 39), (x + 3, 39), (x + 1, 45)], fill=c["ice"])

    dome = behind(32, 32)
    draw = ImageDraw.Draw(dome)
    draw.ellipse([2, 9, 29, 23], fill=c["iron"], outline=c["night"])
    draw.ellipse([8, 4, 23, 17], fill=c["iron"], outline=c["night"])
    draw.arc([10, 6, 21, 15], 180, 290, fill=c["iron_lit"], width=2)
    draw.line([4, 16, 27, 16], fill=c["iron_lit"])
    for x in (7, 15, 23):
        draw.rectangle([x, 18, x + 1, 19], fill=c["gold"])

    drill = behind(64, 96)
    draw = ImageDraw.Draw(drill)
    ramp = ("iron", "stone_dark", "stone", "stone_lit", "ice", "stone_lit", "stone", "stone", "stone_dark", "iron")
    for x in range(5, 59):    # (the body, a cylinder lit from the left)
        draw.line([x, 32, x, 88], fill=c[ramp[(x - 5) * len(ramp) // 54]])
    for x in range(3, 61):    # (the bit: a cone, its flutes winding round)
        top = 2 + abs(x - 31) * 24 // 29
        for y in range(top, 27):
            flute = (y * 2 + (x - 3)) % 14
            shade = "ice" if x < 26 else "stone_lit" if x < 44 else "stone"
            draw.point((x, y), fill=c["iron"] if flute < 2 else c["snow"] if flute < 4 and x < 31 else c[shade])
    draw.line([3, 26, 31, 2], fill=c["night"])
    draw.line([31, 2, 60, 26], fill=c["night"])
    draw.rectangle([2, 27, 61, 35], fill=c["stone"], outline=c["night"])
    for x in range(6, 60, 7):
        draw.rectangle([x, 29, x + 3, 33], fill=c["iron"])
        draw.line([x, 29, x + 3, 29], fill=c["ice"])
    draw.line([4, 36, 4, 90], fill=c["night"])
    draw.line([59, 36, 59, 90], fill=c["night"])
    draw.ellipse([11, 38, 52, 66], fill=c["iron_lit"], outline=c["night"])    # (the doorway)
    draw.rectangle([11, 52, 52, 90], fill=c["iron_lit"], outline=c["night"])
    draw.ellipse([15, 42, 48, 66], fill=c["night"])
    draw.rectangle([15, 53, 48, 90], fill=c["night"])
    for x, y in ((7, 42), (56, 42), (7, 62), (56, 62), (7, 80), (56, 80)):
        draw.rectangle([x, y, x + 1, y + 1], fill=c["ice"])
    for x, y, w in ((0, 86, 16), (10, 89, 14), (42, 89, 14), (48, 85, 15)):    # (the snow it broke through)
        draw.polygon([(x, 95), (x + 3, y), (x + w // 2, y + 3), (x + w - 3, y - 2), (x + w, 95)], fill=c["snow"],
                     outline=c["snow_dark"])
    draw.rectangle([15, 91, 48, 95], fill=c["snow_mid"])

    foot, _ = canvas(64, 32, c["snow"])    # (the floor at its foot: heaved and cracked snow)
    for x in (0, 32):
        foot.paste(ground, (x, 0))
    draw = ImageDraw.Draw(foot)
    for x, y in ((0, 0), (9, 4), (22, 7), (36, 6), (50, 2)):
        draw.polygon([(x, y), (x + 8, y - 2), (x + 14, y + 4), (x + 6, y + 8)], fill=c["snow_mid"], outline=c["snow_dark"])
        draw.line([x + 2, y, x + 8, y - 1], fill=c["snow"])
    for a, b in (((6, 10), (2, 19)), ((30, 12), (33, 22)), ((56, 9), (62, 17))):
        draw.line([a, b], fill=c["snow_dark"])

    return ([sky, ledge_a, ledge_b, hedge, rail, ground, dip, side,
             side_edge(rail, c["stone"], c["snow"]), side_edge(hedge, c["stone"], c["snow"])]
            + edge_blocks(ground, c["stone"], c["snow_dark"])
            + cut(bed) + cut(sign) + cut(dome) + cut(drill) + cut(foot))


def dojo_blocks():
    c = DOJO
    wall, draw = canvas(32, 32, c["wall"])
    draw.rectangle([0, 0, 1, 31], fill=c["wall_dark"])
    draw.line([2, 0, 2, 31], fill=c["line"])
    draw.rectangle([8, 26, 24, 28], fill=c["wall_dark"])
    beam = wall.copy()
    draw = ImageDraw.Draw(beam)
    draw.rectangle([0, 8, 31, 23], fill=c["beam"])
    draw.line([0, 9, 31, 9], fill=c["beam_lit"], width=2)
    draw.rectangle([14, 12, 18, 18], fill=c["gold"])
    trim = wall.copy()
    draw = ImageDraw.Draw(trim)
    draw.rectangle([0, 18, 31, 31], fill=c["beam"])
    draw.line([0, 19, 31, 19], fill=c["beam_lit"], width=2)
    draw.line([0, 30, 31, 30], fill=c["edge"], width=2)

    def mat(colour, weave):
        img, draw = canvas(32, 32, colour)
        for y in range(3, 32, 6):
            for x in range((y // 6) % 2 * 4, 32, 8):
                draw.line([x, y, x + 3, y], fill=weave)
        draw.line([0, 0, 31, 0], fill=c["edge"])
        draw.line([0, 0, 0, 31], fill=c["edge"])
        return img

    mat_a, mat_b = mat(c["mat"], c["mat_dark"]), mat(c["mat_dark"], c["mat"])
    side, draw = canvas(32, 32, c["wall_dark"])
    draw.line([0, 15, 31, 15], fill=c["black"])
    draw.line([15, 0, 15, 31], fill=c["black"])

    def over_hall(width, height, foot=True):
        """The hall's wall behind an object; with 'foot', its foot is on the floor's back edge"""
        img, _ = canvas(width, height, c["wall"])
        for x in range(0, width, 32):
            for y in range(0, height, 32):
                img.paste(wall, (x, y))
            if foot:
                img.paste(trim, (x, height - 32))
        return img

    door = over_hall(64, 128)
    draw = ImageDraw.Draw(door)
    draw.rectangle([2, 8, 61, 127], fill=c["wood"])
    for x in (6, 34):
        draw.rectangle([x, 14, x + 23, 120], fill=c["paper"])
        for y in range(14, 121, 21):
            draw.line([x, y, x + 23, y], fill=c["wood"], width=2)
        for gx in (x + 7, x + 15):
            draw.line([gx, 14, gx, 120], fill=c["wood"], width=2)
    banner = over_hall(32, 96, foot=False)
    banner.paste(beam, (0, 0))    # (its top hangs on the beam)
    draw = ImageDraw.Draw(banner)
    draw.rectangle([4, 2, 27, 5], fill=c["gold"])
    draw.polygon([(6, 6), (25, 6), (25, 70), (16, 80), (6, 70)], fill=c["red"])
    draw.ellipse([9, 18, 22, 31], outline=c["gold"], width=2)
    for y in (40, 48, 56):
        draw.line([11, y, 20, y], fill=c["gold"], width=3)
    rack = over_hall(64, 64)
    draw = ImageDraw.Draw(rack)
    draw.rectangle([4, 6, 59, 63], fill=c["black"])
    for n, y in enumerate((12, 28, 44)):
        draw.rectangle([8, y, 55, y + 10], fill=c["wall_dark"])
        for x in range(12, 52, 8):
            draw.rectangle([x, y + 3, x + 3, y + 6], fill=c["glow"] if (x // 8 + n) % 3 else c["red"])

    def doorway(inside, frame):
        img, draw = canvas(64, 96, c["wall_dark"])
        draw.rectangle([6, 8, 57, 95], fill=frame)
        draw.rectangle([10, 12, 53, 95], fill=inside)
        draw.rectangle([0, 0, 63, 5], fill=c["beam"])
        return img, draw

    exit_door, draw = doorway(c["black"], c["wood"])
    draw.rectangle([24, 16, 39, 24], fill=c["glow"])
    entry, draw = doorway(c["black"], c["red"])
    draw.ellipse([22, 26, 41, 45], outline=c["gold"], width=3)

    return ([wall, beam, trim, mat_a, mat_b, side,
             side_edge(trim, c["wall_dark"], c["line"]), side_edge(wall, c["wall_dark"], c["line"])]
            + edge_blocks(mat_a, c["wall_dark"], c["edge"])
            + cut(door) + cut(banner) + cut(rack) + cut(exit_door) + cut(entry))


def sheet(blocks):
    """The blocks one under another: the packer's frame is then 4 cells a block, in order"""
    img = Image.new("RGBA", (32, 32 * len(blocks)), (0, 0, 0, 255))
    for n, block in enumerate(blocks):
        img.paste(block, (0, 32 * n))
    return img


# ---------------------------------------------------------------------------
# Main functions
# ---------------------------------------------------------------------------

def generate_all_art(out_dir: str) -> None:
    """Generate all placeholder art and write to out_dir."""
    os.makedirs(out_dir, exist_ok=True)

    # The Snow Park boss's pictures
    tora_idle = create_tora_idle()
    tora_walk_a = create_tora_walk_a()
    tora_walk_b = create_tora_walk_b()
    tora_leap = create_tora_leap()
    tora_breath = create_tora_breath()
    tora_hurt = create_tora_hurt()
    tora_down = create_tora_down()
    tora_puff = create_tora_puff()

    # Save Tora sprites
    for name, img in [
        ("tora_idle", tora_idle),
        ("tora_walk_a", tora_walk_a),
        ("tora_walk_b", tora_walk_b),
        ("tora_leap", tora_leap),
        ("tora_breath", tora_breath),
        ("tora_hurt", tora_hurt),
        ("tora_down", tora_down),
        ("tora_puff", tora_puff),
    ]:
        img.save(os.path.join(out_dir, f"{name}.png"), "PNG")

    # Generate Shogun sprites for Dojo
    shogun_idle = create_shogun_idle()
    shogun_walk_a = create_shogun_walk_a()
    shogun_walk_b = create_shogun_walk_b()
    shogun_charge = create_shogun_charge()
    shogun_slash = create_shogun_slash()
    shogun_hurt = create_shogun_hurt()
    shogun_down = create_shogun_down()

    # Save Shogun sprites
    for name, img in [
        ("shogun_idle", shogun_idle),
        ("shogun_walk_a", shogun_walk_a),
        ("shogun_walk_b", shogun_walk_b),
        ("shogun_charge", shogun_charge),
        ("shogun_slash", shogun_slash),
        ("shogun_hurt", shogun_hurt),
        ("shogun_down", shogun_down),
    ]:
        img.save(os.path.join(out_dir, f"{name}.png"), "PNG")

    # The stages' background blocks
    sheet(snow_blocks()).save(os.path.join(out_dir, "snow_blocks.png"), "PNG")
    sheet(dojo_blocks()).save(os.path.join(out_dir, "dojo_blocks.png"), "PNG")



def get_colors_from_png(png_path: str) -> set:
    """Read a PNG file and return the set of unique RGBA colors used."""
    img = Image.open(png_path)
    pixels = []
    for y in range(img.height):
        for x in range(img.width):
            pixels.append(img.getpixel((x, y)))
    return set(pixels)


def self_test():
    """Run self-test to verify generated art."""
    with tempfile.TemporaryDirectory() as tmpdir:
        generate_all_art(tmpdir)

        # Check that files exist
        required_files = [
            "tora_idle.png", "tora_walk_a.png", "tora_walk_b.png",
            "tora_leap.png", "tora_breath.png", "tora_hurt.png",
            "tora_down.png", "tora_puff.png",
            "shogun_idle.png", "shogun_walk_a.png", "shogun_walk_b.png",
            "shogun_charge.png", "shogun_slash.png", "shogun_hurt.png",
            "shogun_down.png",
            "snow_blocks.png", "dojo_blocks.png",
        ]

        for filename in required_files:
            path = os.path.join(tmpdir, filename)
            if not os.path.exists(path):
                print(f"self-test FAIL: {filename} does not exist")
                sys.exit(1)

        # Check sizes - Tora and Shogun sprites are 64x64
        for name in ["tora_idle", "tora_walk_a", "tora_walk_b", "tora_leap",
                     "tora_breath", "tora_hurt", "tora_down", "tora_puff"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (64, 64):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        for name in ["shogun_idle", "shogun_walk_a", "shogun_walk_b",
                     "shogun_charge", "shogun_slash", "shogun_hurt", "shogun_down"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (64, 64):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        # A stage's sheet: whole blocks, at most 64 of them, opaque, one palette
        for name in ["snow_blocks", "dojo_blocks"]:
            img = Image.open(os.path.join(tmpdir, f"{name}.png")).convert("RGBA")
            colours = img.getcolors(1 << 16)
            if img.width != 32 or img.height % 32 or img.height > 64 * 32:
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)
            if len(colours) > 15 or any(colour[3] != 255 for _, colour in colours):
                print(f"self-test FAIL: {name}.png has {len(colours)} colours or a see-through pixel")
                sys.exit(1)

        # Each boss's pictures share one palette of at most 15 colours
        for boss in ("tora_", "shogun_"):
            colours = set()
            for name in required_files:
                if name.startswith(boss):
                    img = Image.open(os.path.join(tmpdir, name)).convert("RGBA")
                    colours.update(colour[:3] for _, colour in img.getcolors(1 << 16) if colour[3] >= 128)
            if len(colours) > 15:
                print(f"self-test FAIL: the {boss}images use {len(colours)} colors, max is 15")
                sys.exit(1)

        # Check that PNGs differ (no two files should be identical)
        all_files = list(required_files)
        for i in range(len(all_files)):
            for j in range(i + 1, len(all_files)):
                file1 = os.path.join(tmpdir, all_files[i])
                file2 = os.path.join(tmpdir, all_files[j])
                with open(file1, "rb") as f1:
                    bytes1 = bytearray(f1.read())
                with open(file2, "rb") as f2:
                    bytes2 = bytearray(f2.read())
                if bytes1 == bytes2:
                    print(f"self-test FAIL: {all_files[i]} and {all_files[j]} are identical")
                    sys.exit(1)

        print("self-test OK")


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def main() -> None:
    parser = argparse.ArgumentParser(description="Placeholder art generator for TMNT port.")
    parser.add_argument("--out", "-o", type=str, default=None,
                        help="Output directory (default: current dir)")
    parser.add_argument("--self-test", action="store_true",
                        help="Run self-test and exit")

    args = parser.parse_args()

    if args.self_test:
        self_test()
        return

    if not args.out:
        sys.stderr.write("Error: --out DIR is required\n")
        sys.exit(2)

    generate_all_art(args.out)
    print(f"Art generated in {args.out}")


if __name__ == "__main__":
    main()
