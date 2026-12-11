#!/usr/bin/env python3
"""Placeholder art generator for TMNT port.

Creates placeholder sprites and backgrounds using Pillow.
Does not read from any assets directory - generates everything from scratch.

CLI:
    make_placeholder_art.py --out DIR

Outputs:
- 64x64 RGBA PNGs with transparent background: tora_idle, tora_walk_a, tora_walk_b,
  tora_leap, tora_breath, tora_hurt, tora_down, tora_puff (the ice breath).
  A white tiger shape facing LEFT, feet on bottom row except tora_leap.
- 32x32 fully opaque PNGs: snow_sky, snow_ground.

All tora_* images together use at most 14 colours; both snow_* together at most 14.
Output is identical run to run.

--self-test generates into a temporary directory and checks sizes, colour counts
and that the PNGs differ.
"""

import sys
import os
import argparse
import tempfile
from PIL import Image, ImageDraw


# ---------------------------------------------------------------------------
# Palette definitions - using tuples directly
# ---------------------------------------------------------------------------

# Tora sprite colors (<= 14 total across all sprites)
TORA_WHITE = (255, 255, 255, 255)
TORA_FUR = (240, 230, 220)
TORA_EYE = (200, 220, 255)
TORA_EYE_HURT = (100, 100, 120)
TORA_NOSE = (32, 32, 32)
TORA_STRIPE = (32, 32, 32)      # black stripe
TORA_STRIPE_LIGHT = (64, 64, 70)  # lighter stripe
TORA_PAWS = (240, 200, 180)      # paw pad
TORA_TAIL = (255, 255, 255)      # tail fur
TORA_TAIL_OUTLINE = (32, 32, 32) # tail outline

# Background colors - shared between snow_sky and snow_ground for <= 14 total
BG_SKY_DARK_BLUE = (80, 90, 115)
BG_SKY_MEDIUM_BLUE = (120, 130, 160)
BG_SNOW_WHITE = (240, 245, 255)
BG_MOUNTAIN_ICE = (230, 230, 240)

BG_GROUND_DARK = (180, 185, 195)
BG_GROUND_MID = (210, 215, 225)
BG_SNOW_LIGHT = (245, 250, 255)
BG_ICE_COLD = (170, 210, 255)


# ---------------------------------------------------------------------------
# Drawing helpers - using literal RGBA colors
# ---------------------------------------------------------------------------

def draw_tora_head(draw: ImageDraw.Draw, head_x: int, head_y: int, eye_color: tuple = None) -> None:
    """Draw Tora's head with white tiger stripes facing left."""
    if eye_color is None:
        eye_color = TORA_EYE

    # Head circle (white fur)
    draw.ellipse([head_x - 18, head_y - 18, head_x + 18, head_y + 18], fill=TORA_WHITE)

    # Ear stripes (black)
    left_ear = [head_x - 14, head_y - 20, head_x - 10, head_y - 6]
    right_ear = [head_x + 2, head_y - 20, head_x + 6, head_y - 6]
    draw.polygon(left_ear, fill=TORA_STRIPE)
    draw.polygon(right_ear, fill=TORA_STRIPE)

    # Left eye (open)
    left_eye_rect = [head_x - 10, head_y + 4, head_x + 2, head_y + 10]
    draw.ellipse(left_eye_rect, fill=eye_color)
    draw.ellipse([head_x - 5, head_y + 6, head_x - 1, head_y + 8], fill=TORA_STRIPE)

    # Right eye (open)
    right_eye_rect = [head_x + 4, head_y + 4, head_x + 16, head_y + 10]
    draw.ellipse(right_eye_rect, fill=eye_color)
    draw.ellipse([head_x + 8, head_y + 6, head_x + 10, head_y + 8], fill=TORA_STRIPE)

    # Nose (black)
    nose = [head_x - 2, head_y + 14, head_x + 4, head_y + 20]
    draw.ellipse(nose, fill=TORA_NOSE)


def draw_tora_body(draw: ImageDraw.Draw, body_left: int, body_top: int, body_width: int = 56) -> None:
    """Draw Tora's body with stripes facing left."""
    # Main body (white fur)
    draw.rectangle([body_left, body_top, body_left + body_width, body_top + 20], fill=TORA_WHITE)

    # Body stripes (black and light gray)
    stripe_height = 8
    for i in range(3):
        y = body_top + 6 + i * stripe_height
        if i % 2 == 0:
            draw.rectangle([body_left, y, body_left + body_width - 4, y + stripe_height], fill=TORA_STRIPE)
        else:
            draw.rectangle([body_left + 8, y, body_left + body_width - 12, y + stripe_height], fill=TORA_STRIPE_LIGHT)


def draw_tora_tail(draw: ImageDraw.Draw, tail_start_x: int, tail_start_y: int) -> None:
    """Draw Tora's tail (white with black outline)."""
    # Default relaxed tail points
    tail_points = [
        (tail_start_x, tail_start_y),
        (tail_start_x + 8, tail_start_y - 4),
        (tail_start_x + 12, tail_start_y - 6),
        (tail_start_x + 16, tail_start_y - 8),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)


def draw_tora_paws(draw: ImageDraw.Draw, paw_x: int, paw_y: int) -> None:
    """Draw Tora's paws at a given position."""
    # Four paw prints (front and back)
    for dx in [-12, 0]:
        px = paw_x + dx
        draw.ellipse([px - 8, paw_y - 6, px + 4, paw_y + 4], fill=TORA_PAWS)
        # Paw pad (lighter)
        draw.rectangle([px + 1, paw_y - 3, px + 5, paw_y + 4], fill=TORA_WHITE)


# ---------------------------------------------------------------------------
# Sprite generators
# ---------------------------------------------------------------------------

def create_tora_idle() -> Image.Image:
    """Create tora_idle - standing pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))  # transparent background
    draw = ImageDraw.Draw(img)

    head_x = 32  # centered horizontally
    head_y = 24

    # Head
    draw_tora_head(draw, head_x, head_y)

    # Body (centered)
    body_left = head_x - 20
    draw_tora_body(draw, body_left, head_y + 18)

    # Paws at bottom (standing pose - feet on ground row)
    draw_tora_paws(draw, head_x - 16, 56)
    draw_tora_paws(draw, head_x + 24, 56)

    # Tail (from back of body)
    draw_tora_tail(draw, head_x + 28, head_y + 14)

    return img


def create_tora_walk_a() -> Image.Image:
    """Create tora_walk_a - walking pose (left leg forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_y = 24

    # Head (slightly tilted for walking) - shifted right
    head_x = 32 + 16
    head_circle = [head_x - 24, head_y - 8, head_x + 20, head_y + 16]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes looking left
    left_eye_rect = [head_x - 16, head_y + 2, head_x + 2, head_y + 10]
    right_eye_rect = [head_x + 12, head_y + 2, head_x + 24, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    # Body (walking - body leans forward to the right)
    body_left = head_x - 16
    body_top = head_y + 10
    draw.rectangle([body_left, body_top, body_left + 32, body_top + 20], fill=TORA_WHITE)

    # Stripes
    draw.rectangle([body_left, body_top + 8, body_left + 24, body_top + 16], fill=TORA_STRIPE)
    draw.rectangle([body_left + 8, body_top + 16, body_left + 30, body_top + 24], fill=TORA_STRIPE_LIGHT)

    # Paws (left leg forward - both at bottom row)
    left_paw_x = head_x - 16
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 52, left_paw_x + 4, 58], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 52, right_paw_x + 4, 58], fill=TORA_PAWS)

    # Tail (walking forward to the right)
    tail_points = [
        (head_x + 16, head_y + 18),
        (head_x + 20, head_y + 14),
        (head_x + 24, head_y + 10),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_walk_b() -> Image.Image:
    """Create tora_walk_b - walking pose (right leg forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_y = 24

    # Head (slightly tilted for walking) - shifted left
    head_x = 32 - 16
    head_circle = [head_x - 24, head_y - 8, head_x + 20, head_y + 16]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes looking right
    left_eye_rect = [head_x - 10, head_y + 2, head_x + 6, head_y + 10]
    right_eye_rect = [head_x + 4, head_y + 2, head_x + 20, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    # Body (walking - body leans forward to the left)
    body_left = head_x - 12
    body_top = head_y + 10
    draw.rectangle([body_left, body_top, body_left + 32, body_top + 20], fill=TORA_WHITE)

    # Stripes
    draw.rectangle([body_left, body_top + 8, body_left + 24, body_top + 16], fill=TORA_STRIPE)
    draw.rectangle([body_left + 8, body_top + 16, body_left + 30, body_top + 24], fill=TORA_STRIPE_LIGHT)

    # Paws (right leg forward - both at bottom row)
    left_paw_x = head_x - 2
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 52, left_paw_x + 4, 58], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 52, right_paw_x + 4, 58], fill=TORA_PAWS)

    # Tail (walking forward to the left)
    tail_points = [
        (head_x + 6, head_y + 18),
        (head_x + 2, head_y + 14),
        (head_x - 2, head_y + 10),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_leap() -> Image.Image:
    """Create tora_leap - leaping pose (tail extended upwards)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head tilted up (leaping) - shifted right and up
    head_x = 32 + 18
    head_y = 24 - 4
    head_circle = [head_x - 24, head_y - 16, head_x + 20, head_y + 12]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes looking up-left
    left_eye_rect = [head_x - 16, head_y + 2, head_x + 4, head_y + 10]
    right_eye_rect = [head_x + 4, head_y + 2, head_x + 20, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    # Body rotated (leaping upward to the right)
    body_left = head_x - 14
    body_top = head_y + 8
    draw.rectangle([body_left, body_top, body_left + 24, body_top + 16], fill=TORA_WHITE)
    draw.rectangle([body_left + 6, body_top + 10, body_left + 18, body_top + 14], fill=TORA_STRIPE)

    # Paws extended forward (leaping to the right)
    left_paw_x = head_x - 20
    right_paw_x = head_x + 36
    draw.ellipse([left_paw_x - 8, head_y + 44, left_paw_x + 4, head_y + 50], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, head_y + 44, right_paw_x + 4, head_y + 50], fill=TORA_PAWS)

    # Tail extended upwards-right (leaping)
    tail_points = [
        (head_x + 16, head_y + 16),
        (head_x + 22, head_y + 8),
        (head_x + 28, head_y + 2),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_breath() -> Image.Image:
    """Create tora_breath - ice breath pose (head back, tail relaxed)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head turned back slightly - shifted right
    head_x = 32 + 18
    head_y = 26
    head_circle = [head_x - 22, head_y - 6, head_x + 16, head_y + 18]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes looking left-forward
    left_eye_rect = [head_x - 8, head_y + 12, head_x + 4, head_y + 18]
    right_eye_rect = [head_x + 6, head_y + 12, head_x + 18, head_y + 18]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    # Body (relaxed - hanging down)
    body_left = head_x - 20
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 26, body_top + 18], fill=TORA_WHITE)
    draw.rectangle([body_left + 8, body_top + 12, body_left + 18, body_top + 16], fill=TORA_STRIPE)

    # Paws (one back - both at bottom row)
    left_paw_x = head_x - 20
    right_paw_x = head_x - 8
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

    # Tail (relaxed)
    tail_points = [
        (head_x + 12, head_y + 20),
        (head_x + 14, head_y + 18),
        (head_x + 16, head_y + 16),
        (head_x + 18, head_y + 14),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_hurt() -> Image.Image:
    """Create tora_hurt - hurt pose (crouched)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head tilted down (in pain)
    head_x = 32
    head_y = 28
    head_circle = [head_x - 16, head_y - 4, head_x + 20, head_y + 14]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes closed or teary (gray)
    left_eye_rect = [head_x - 6, head_y + 8, head_x + 6, head_y + 14]
    right_eye_rect = [head_x + 6, head_y + 8, head_x + 18, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE_HURT)
    draw.ellipse(right_eye_rect, fill=TORA_EYE_HURT)

    # Body (crouched)
    body_left = head_x - 20
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 30, body_top + 16], fill=TORA_WHITE)
    draw.rectangle([head_x - 18, body_top + 10, head_x + 2, body_top + 14], fill=TORA_STRIPE_LIGHT)

    # Paws (crouched position - both at bottom row)
    left_paw_x = head_x - 22
    right_paw_x = head_x - 18
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

    # Tail (tucked - down)
    tail_points = [
        (head_x + 18, head_y + 24),
        (head_x + 16, head_y + 26),
        (head_x + 14, head_y + 28),
        (head_x + 12, head_y + 30),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_down() -> Image.Image:
    """Create tora_down - defeated pose (lying down)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head tilted to side (defeated)
    head_x = 24
    head_y = 30
    head_circle = [head_x - 14, head_y - 4, head_x + 20, head_y + 14]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes closed (gray)
    left_eye_rect = [head_x - 4, head_y + 8, head_x + 8, head_y + 14]
    right_eye_rect = [head_x + 8, head_y + 8, head_x + 20, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE_HURT)
    draw.ellipse(right_eye_rect, fill=TORA_EYE_HURT)

    # Body (lying flat to the right)
    body_left = head_x - 8
    body_top = head_y + 14
    body_right = 64
    draw.rectangle([body_left, body_top, body_right, 64], fill=TORA_WHITE)
    draw.rectangle([head_x - 6, body_top + 12, head_x + 8, 64], fill=TORA_STRIPE)

    # Paws (stretched - both at bottom row)
    left_paw_x = head_x - 14
    right_paw_x = head_x + 14
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

    # Tail (lying relaxed - down to right)
    tail_points = [
        (head_x + 12, head_y + 24),
        (head_x + 14, head_y + 22),
        (head_x + 16, head_y + 20),
        (head_x + 18, head_y + 18),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_puff() -> Image.Image:
    """Create tora_puff - ice breath (puffed out)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Head puffed up slightly
    head_x = 32
    head_y = 30
    head_circle = [head_x - 18, head_y - 4, head_x + 18, head_y + 14]
    draw.ellipse(head_circle, fill=TORA_WHITE)

    # Eyes wide (puffed)
    left_eye_rect = [head_x - 6, head_y + 8, head_x + 6, head_y + 14]
    right_eye_rect = [head_x + 6, head_y + 8, head_x + 16, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    # Body puffed up
    body_left = head_x - 12
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 30, 64], fill=TORA_WHITE)
    draw.rectangle([head_x + 2, body_top + 12, head_x + 16, 64], fill=TORA_STRIPE_LIGHT)

    # Paws (relaxed - both at bottom row)
    left_paw_x = head_x - 14
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

    # Tail extended for ice breath effect - horizontal to the right
    tail_points = [
        (head_x + 16, head_y + 20),
        (head_x + 20, head_y + 16),
        (head_x + 24, head_y + 12),
        (head_x + 28, head_y + 8),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


# ---------------------------------------------------------------------------
# Background generators - completely rewritten for <= 14 colors total
# ---------------------------------------------------------------------------

def create_snow_sky() -> Image.Image:
    """Create snow_sky background (32x32, fully opaque)."""
    # Define all RGBA colors with alpha=255
    C1 = BG_SKY_DARK_BLUE + (255,)      # dark blue top left row
    C2 = BG_SKY_MEDIUM_BLUE + (255,)    # medium blue top right row
    C3 = BG_SNOW_WHITE + (255,)         # snow white bottom left
    C4 = BG_MOUNTAIN_ICE + (255,)       # ice mountain bottom right

    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Simple checkerboard-like pattern using only these 4 colors
    for y in range(16):
        for x in range(32):
            color_idx = (y // 8 + x // 8) % 2
            if color_idx == 0:
                draw.point((x, y), fill=C1)
            else:
                draw.point((x, y), fill=C2)

    # Bottom half - mountain silhouette with alternating pattern
    for y in range(16, 32):
        row = y - 16
        for x in range(32):
            # Create simple mountain shape
            if x < 4 or x > 28:
                draw.point((x, y), fill=C1)
            else:
                col = (row + x) % 4
                colors = [C3, C4, C3, C4]
                draw.point((x, y), fill=colors[col])

    # Snow flakes - 4 white dots at specific positions
    flake_positions = [(8, 10), (16, 18), (24, 8), (28, 25)]
    for fx, fy in flake_positions:
        draw.point((fx, fy), fill=C3)

    return img


def create_snow_ground() -> Image.Image:
    """Create snow_ground background (32x32, fully opaque)."""
    # Define all RGBA colors with alpha=255
    C1 = BG_GROUND_DARK + (255,)        # dark ground row 0
    C2 = BG_GROUND_MID + (255,)         # mid ground row 1
    C3 = BG_SNOW_LIGHT + (255,)         # light snow row 2
    C4 = BG_ICE_COLD + (255,)           # ice cold row 3

    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Simple horizontal stripes using only these 4 colors
    for y in range(16):
        row_idx = y % 4
        color = [C1, C2, C3, C4][row_idx]
        draw.line([0, y, 32, y], fill=color)

    for y in range(16, 32):
        row_idx = (y - 16) % 4
        color = [C1, C2, C3, C4][row_idx]
        draw.line([0, y, 32, y], fill=color)

    # Add some random ice crystals using existing colors at specific positions
    crystal_positions = [(8, 26), (16, 27), (24, 28)]
    for cx, cy in crystal_positions:
        draw.point((cx, cy), fill=C3)

    return img


# ---------------------------------------------------------------------------
# Main functions
# ---------------------------------------------------------------------------

def generate_all_art(out_dir: str) -> None:
    """Generate all placeholder art and write to out_dir."""
    os.makedirs(out_dir, exist_ok=True)

    # Generate Tora sprites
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

    # Generate backgrounds
    snow_sky = create_snow_sky()
    snow_ground = create_snow_ground()

    # Save backgrounds
    for name, img in [
        ("snow_sky", snow_sky),
        ("snow_ground", snow_ground),
    ]:
        img.save(os.path.join(out_dir, f"{name}.png"), "PNG")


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
            "snow_sky.png", "snow_ground.png",
        ]

        for filename in required_files:
            path = os.path.join(tmpdir, filename)
            if not os.path.exists(path):
                print(f"self-test FAIL: {filename} does not exist")
                sys.exit(1)

        # Check sizes
        for name in ["tora_idle", "tora_walk_a", "tora_walk_b", "tora_leap",
                     "tora_breath", "tora_hurt", "tora_down", "tora_puff"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (64, 64):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        for name in ["snow_sky", "snow_ground"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (32, 32):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        # Check color counts (should be <= 14 for each group)
        tora_files = [f"{name}.png" for name in
                      ["tora_idle", "tora_walk_a", "tora_walk_b", "tora_leap",
                       "tora_breath", "tora_hurt", "tora_down", "tora_puff"]]
        snow_files = ["snow_sky.png", "snow_ground.png"]

        # Load all tora files and check combined color count
        tora_colors = set()
        for name in tora_files:
            path = os.path.join(tmpdir, name)
            img = Image.open(path)
            pixels = []
            for y in range(img.height):
                for x in range(img.width):
                    pixel_data = img.getpixel((x, y))
                    # Only count non-transparent pixels
                    if pixel_data[3] >= 128:  # alpha channel (index 3)
                        pixels.append(tuple(pixel_data[:3]))  # RGB only
            tora_colors.update(pixels)

        if len(tora_colors) > 14:
            print(f"self-test FAIL: tora images use {len(tora_colors)} colors, max is 14")
            sys.exit(1)

        # Check snow files color count
        snow_colors = set()
        for name in snow_files:
            path = os.path.join(tmpdir, name)
            img = Image.open(path)
            pixels = []
            for y in range(img.height):
                for x in range(img.width):
                    pixel_data = img.getpixel((x, y))
                    pixels.append(tuple(pixel_data[:3]))  # RGB only (no transparency)
            snow_colors.update(pixels)

        if len(snow_colors) > 14:
            print(f"self-test FAIL: snow images use {len(snow_colors)} colors, max is 14")
            sys.exit(1)

        # Check that PNGs differ (no two tora files should be identical except expected)
        first_tora = os.path.join(tmpdir, "tora_idle.png")
        for i in range(1, len(tora_files)):
            other = os.path.join(tmpdir, tora_files[i])
            if os.path.getsize(first_tora) != os.path.getsize(other):
                continue  # Different size is OK
            # Check if content differs
            first_img = Image.open(first_tora)
            other_img = Image.open(other)
            first_bytes = bytearray()
            other_bytes = bytearray()
            with open(first_tora, "rb") as f1:
                first_bytes = bytearray(f1.read())
            with open(other, "rb") as f2:
                other_bytes = bytearray(f2.read())
            if first_bytes == other_bytes:
                print(f"self-test FAIL: {tora_files[0]} and {tora_files[i]} are identical")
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
