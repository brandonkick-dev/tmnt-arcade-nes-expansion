#!/usr/bin/env python3
"""Placeholder art generator for TMNT port.

Creates placeholder sprites and backgrounds using Pillow.
Does not read from any assets directory - generates everything from scratch.

CLI:
    make_placeholder_art.py --out DIR

Outputs for Snow Park (Tora):
- 64x64 RGBA PNGs with transparent background: tora_idle, tora_walk_a, tora_walk_b,
  tora_leap, tora_breath, tora_hurt, tora_down, tora_puff.
- 32x32 fully opaque PNGs: snow_sky, snow_ground.

Outputs for Dojo (Shogun):
- Seven 64x64 RGBA PNGs: shogun_idle, shogun_walk_a, shogun_walk_b,
  shogun_charge, shogun_slash, shogun_hurt, shogun_down.
  Metal grey and red palette (recognizably not Tora's).

Outputs for Dojo tiles:
- Three 32x32 fully opaque PNGs: dojo_wall, dojo_floor, dojo_panel.
  The panel tile uses only colour index 14 for its lit part.

All images within the packer's limits: <= 15 colours total for sprites,
index 0 transparent for sprites with RGBA mode, 16x16 aligned tiles.
Output is identical run to run.

--self-test generates into a temporary directory and checks sizes, colour counts
and that PNGs differ, plus extra Dojo-specific checks (panel uses only index 14).
"""

import sys
import os
import argparse
import tempfile
from PIL import Image, ImageDraw


# ---------------------------------------------------------------------------
# Palette definitions - using tuples directly
# ---------------------------------------------------------------------------

# Tora sprite colors (white tiger)
TORA_WHITE = (255, 255, 255, 255)
TORA_FUR = (240, 230, 220)
TORA_EYE = (200, 220, 255)
TORA_EYE_HURT = (100, 100, 120)
TORA_NOSE = (32, 32, 32)
TORA_STRIPE = (32, 32, 32)      # black stripe
TORA_STRIPE_LIGHT = (64, 64, 70)  # lighter stripe
TORA_PAWS = (240, 200, 180)      # paw pad
TORA_TAIL = (255, 255, 255)      # tail fur
TORA_TAIL_OUTLINE = (32, 32, 32)

# Snow Park background colors (<= 14 total across snow_sky and snow_ground)
BG_SKY_DARK_BLUE = (80, 90, 115)
BG_SKY_MEDIUM_BLUE = (120, 130, 160)
BG_SNOW_WHITE = (240, 245, 255)
BG_MOUNTAIN_ICE = (230, 230, 240)

BG_GROUND_DARK = (180, 185, 195)
BG_GROUND_MID = (210, 215, 225)
BG_SNOW_LIGHT = (245, 250, 255)
BG_ICE_COLD = (170, 210, 255)

# Shogun sprite colors - metal grey and red for the Shredder suit (distinct from Tora's white tiger) - RGB only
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


def draw_tora_paws(draw: ImageDraw.Draw, paw_x: int, paw_y: int) -> None:
    """Draw Tora's paws at a given position."""
    # Four paw prints (front and back)
    for dx in [-12, 0]:
        px = paw_x + dx
        draw.ellipse([px - 8, paw_y - 6, px + 4, paw_y + 4], fill=TORA_PAWS)
        # Paw pad (lighter)
        draw.rectangle([px + 1, paw_y - 3, px + 5, paw_y + 4], fill=TORA_WHITE)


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


# ---------------------------------------------------------------------------
# Sprite generators for Tora (Snow Park)
# ---------------------------------------------------------------------------

def create_tora_idle() -> Image.Image:
    """Create tora_idle - standing pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_x = 32
    head_y = 24

    draw_tora_head(draw, head_x, head_y)

    body_left = head_x - 20
    draw_tora_body(draw, body_left, head_y + 18)

    draw_tora_paws(draw, head_x - 16, 56)
    draw_tora_paws(draw, head_x + 24, 56)

    draw_tora_tail(draw, head_x + 28, head_y + 14)

    return img


def create_tora_walk_a() -> Image.Image:
    """Create tora_walk_a - walking pose (left leg forward)."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_y = 24
    head_x = 32 + 16

    draw.ellipse([head_x - 24, head_y - 8, head_x + 20, head_y + 16], fill=TORA_WHITE)

    left_eye_rect = [head_x - 16, head_y + 2, head_x + 2, head_y + 10]
    right_eye_rect = [head_x + 12, head_y + 2, head_x + 24, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    body_left = head_x - 16
    body_top = head_y + 10
    draw.rectangle([body_left, body_top, body_left + 32, body_top + 20], fill=TORA_WHITE)

    draw.rectangle([body_left, body_top + 8, body_left + 24, body_top + 16], fill=TORA_STRIPE)
    draw.rectangle([body_left + 8, body_top + 16, body_left + 30, body_top + 24], fill=TORA_STRIPE_LIGHT)

    left_paw_x = head_x - 16
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 52, left_paw_x + 4, 58], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 52, right_paw_x + 4, 58], fill=TORA_PAWS)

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
    head_x = 32 - 16

    draw.ellipse([head_x - 24, head_y - 8, head_x + 20, head_y + 16], fill=TORA_WHITE)

    left_eye_rect = [head_x - 10, head_y + 2, head_x + 6, head_y + 10]
    right_eye_rect = [head_x + 4, head_y + 2, head_x + 20, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    body_left = head_x - 12
    body_top = head_y + 10
    draw.rectangle([body_left, body_top, body_left + 32, body_top + 20], fill=TORA_WHITE)

    draw.rectangle([body_left, body_top + 8, body_left + 24, body_top + 16], fill=TORA_STRIPE)
    draw.rectangle([body_left + 8, body_top + 16, body_left + 30, body_top + 24], fill=TORA_STRIPE_LIGHT)

    left_paw_x = head_x - 2
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 52, left_paw_x + 4, 58], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 52, right_paw_x + 4, 58], fill=TORA_PAWS)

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

    head_x = 32 + 18
    head_y = 24 - 4

    draw.ellipse([head_x - 24, head_y - 16, head_x + 20, head_y + 12], fill=TORA_WHITE)

    left_eye_rect = [head_x - 16, head_y + 2, head_x + 4, head_y + 10]
    right_eye_rect = [head_x + 4, head_y + 2, head_x + 20, head_y + 10]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    body_left = head_x - 14
    body_top = head_y + 8
    draw.rectangle([body_left, body_top, body_left + 24, body_top + 16], fill=TORA_WHITE)
    draw.rectangle([body_left + 6, body_top + 10, body_left + 18, body_top + 14], fill=TORA_STRIPE)

    left_paw_x = head_x - 20
    right_paw_x = head_x + 36
    draw.ellipse([left_paw_x - 8, head_y + 44, left_paw_x + 4, head_y + 50], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, head_y + 44, right_paw_x + 4, head_y + 50], fill=TORA_PAWS)

    tail_points = [
        (head_x + 16, head_y + 16),
        (head_x + 22, head_y + 8),
        (head_x + 28, head_y + 2),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

    return img


def create_tora_breath() -> Image.Image:
    """Create tora_breath - ice breath pose."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    head_x = 32 + 18
    head_y = 26

    draw.ellipse([head_x - 22, head_y - 6, head_x + 16, head_y + 18], fill=TORA_WHITE)

    left_eye_rect = [head_x - 8, head_y + 12, head_x + 4, head_y + 18]
    right_eye_rect = [head_x + 6, head_y + 12, head_x + 18, head_y + 18]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    body_left = head_x - 20
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 26, body_top + 18], fill=TORA_WHITE)
    draw.rectangle([body_left + 8, body_top + 12, body_left + 18, body_top + 16], fill=TORA_STRIPE)

    left_paw_x = head_x - 20
    right_paw_x = head_x - 8
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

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

    head_x = 32
    head_y = 28

    draw.ellipse([head_x - 16, head_y - 4, head_x + 20, head_y + 14], fill=TORA_WHITE)

    left_eye_rect = [head_x - 6, head_y + 8, head_x + 6, head_y + 14]
    right_eye_rect = [head_x + 6, head_y + 8, head_x + 18, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE_HURT)
    draw.ellipse(right_eye_rect, fill=TORA_EYE_HURT)

    body_left = head_x - 20
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 30, body_top + 16], fill=TORA_WHITE)
    draw.rectangle([head_x - 18, body_top + 10, head_x + 2, body_top + 14], fill=TORA_STRIPE_LIGHT)

    left_paw_x = head_x - 22
    right_paw_x = head_x - 18
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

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

    head_x = 24
    head_y = 30

    draw.ellipse([head_x - 14, head_y - 4, head_x + 20, head_y + 14], fill=TORA_WHITE)

    left_eye_rect = [head_x - 4, head_y + 8, head_x + 8, head_y + 14]
    right_eye_rect = [head_x + 8, head_y + 8, head_x + 20, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE_HURT)
    draw.ellipse(right_eye_rect, fill=TORA_EYE_HURT)

    body_left = head_x - 8
    body_top = head_y + 14
    body_right = 64
    draw.rectangle([body_left, body_top, body_right, 64], fill=TORA_WHITE)
    draw.rectangle([head_x - 6, body_top + 12, head_x + 8, 64], fill=TORA_STRIPE)

    left_paw_x = head_x - 14
    right_paw_x = head_x + 14
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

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

    head_x = 32
    head_y = 30

    draw.ellipse([head_x - 18, head_y - 4, head_x + 18, head_y + 14], fill=TORA_WHITE)

    left_eye_rect = [head_x - 6, head_y + 8, head_x + 6, head_y + 14]
    right_eye_rect = [head_x + 6, head_y + 8, head_x + 16, head_y + 14]
    draw.ellipse(left_eye_rect, fill=TORA_EYE)
    draw.ellipse(right_eye_rect, fill=TORA_EYE)

    body_left = head_x - 12
    body_top = head_y + 14
    draw.rectangle([body_left, body_top, body_left + 30, 64], fill=TORA_WHITE)
    draw.rectangle([head_x + 2, body_top + 12, head_x + 16, 64], fill=TORA_STRIPE_LIGHT)

    left_paw_x = head_x - 14
    right_paw_x = head_x + 8
    draw.ellipse([left_paw_x - 8, 54, left_paw_x + 4, 60], fill=TORA_PAWS)
    draw.ellipse([right_paw_x - 8, 54, right_paw_x + 4, 60], fill=TORA_PAWS)

    tail_points = [
        (head_x + 16, head_y + 20),
        (head_x + 20, head_y + 16),
        (head_x + 24, head_y + 12),
        (head_x + 28, head_y + 8),
    ]
    draw.polygon(tail_points, fill=TORA_TAIL, outline=TORA_TAIL_OUTLINE)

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
# Background generators for Snow Park
# ---------------------------------------------------------------------------

def create_snow_sky() -> Image.Image:
    """Create snow_sky background (32x32, fully opaque)."""
    C1 = BG_SKY_DARK_BLUE + (255,)
    C2 = BG_SKY_MEDIUM_BLUE + (255,)
    C3 = BG_SNOW_WHITE + (255,)
    C4 = BG_MOUNTAIN_ICE + (255,)

    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Checkerboard pattern top half
    for y in range(16):
        for x in range(32):
            color_idx = (y // 8 + x // 8) % 2
            if color_idx == 0:
                draw.point((x, y), fill=C1)
            else:
                draw.point((x, y), fill=C2)

    # Bottom half - mountain silhouette pattern
    for y in range(16, 32):
        row = y - 16
        for x in range(32):
            if x < 4 or x > 28:
                draw.point((x, y), fill=C1)
            else:
                col = (row + x) % 4
                colors = [C3, C4, C3, C4]
                draw.point((x, y), fill=colors[col])

    # Snow flakes
    flake_positions = [(8, 10), (16, 18), (24, 8), (28, 25)]
    for fx, fy in flake_positions:
        draw.point((fx, fy), fill=C3)

    return img


def create_snow_ground() -> Image.Image:
    """Create snow_ground background (32x32, fully opaque)."""
    C1 = BG_GROUND_DARK + (255,)
    C2 = BG_GROUND_MID + (255,)
    C3 = BG_SNOW_LIGHT + (255,)
    C4 = BG_ICE_COLD + (255,)

    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Horizontal stripes
    for y in range(16):
        row_idx = y % 4
        color = [C1, C2, C3, C4][row_idx]
        draw.line([0, y, 32, y], fill=color)

    for y in range(16, 32):
        row_idx = (y - 16) % 4
        color = [C1, C2, C3, C4][row_idx]
        draw.line([0, y, 32, y], fill=color)

    # Ice crystals
    crystal_positions = [(8, 26), (16, 27), (24, 28)]
    for cx, cy in crystal_positions:
        draw.point((cx, cy), fill=C3)

    return img


# ---------------------------------------------------------------------------
# Tile generators for Dojo background
# ---------------------------------------------------------------------------

def create_dojo_wall() -> Image.Image:
    """Create dojo_wall tile (32x32, fully opaque)."""
    # High-tech metallic wall with subtle patterns
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Base metal grey
    base_color = SHOGUN_METAL_GREY_DARK + (255,)
    light_color = SHOGUN_METAL_GREY_LIGHT + (255,)

    # Grid pattern for high-tech aesthetic
    for y in range(32):
        for x in range(32):
            if (x // 8 + y // 8) % 2 == 0:
                draw.point((x, y), fill=base_color)
            else:
                draw.point((x, y), fill=light_color)

    # Subtle vertical panel lines
    for x in [8, 16, 24]:
        draw.line([(x, 0), (x, 32)], fill=(40, 50, 60, 255), width=2)

    return img


def create_dojo_floor() -> Image.Image:
    """Create dojo_floor tile (32x32, fully opaque)."""
    # High-tech floor with metallic sheen
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Floor colors - dark metallic base with lighter accents
    floor_dark = (50, 60, 70, 255)
    floor_light = (80, 90, 100, 255)

    # Checkerboard pattern
    for y in range(32):
        for x in range(32):
            if (x + y) % 2 == 0:
                draw.point((x, y), fill=floor_dark)
            else:
                draw.point((x, y), fill=floor_light)

    # Subtle grid lines for high-tech appearance
    for y in [8, 16, 24]:
        draw.line([(0, y), (32, y)], fill=(70, 80, 90, 255), width=2)

    return img


def create_dojo_panel() -> Image.Image:
    """Create dojo_panel tile (32x32, fully opaque)."""
    # Hazard panel - only uses color index 14 for lit part
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 255))
    draw = ImageDraw.Draw(img)

    # Dark off-state background
    dark_panel = SHOGUN_METAL_GREY_DARK + (255,)
    lit_color = SHOGUN_HANEBI_RED + (255,)      # This is our color index 14 equivalent

    # Off state - mostly dark
    for y in range(32):
        for x in range(32):
            draw.point((x, y), fill=dark_panel)

    # Lit section on right half (the hazard area)
    for y in range(16, 32):
        for x in range(16, 32):
            draw.point((x, y), fill=lit_color)

    return img


# ---------------------------------------------------------------------------
# Main functions
# ---------------------------------------------------------------------------

def generate_all_art(out_dir: str) -> None:
    """Generate all placeholder art and write to out_dir."""
    os.makedirs(out_dir, exist_ok=True)

    # Generate Tora sprites for Snow Park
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

    # Generate Snow Park backgrounds
    snow_sky = create_snow_sky()
    snow_ground = create_snow_ground()

    # Save backgrounds
    for name, img in [
        ("snow_sky", snow_sky),
        ("snow_ground", snow_ground),
    ]:
        img.save(os.path.join(out_dir, f"{name}.png"), "PNG")

    # Generate Dojo tiles
    dojo_wall = create_dojo_wall()
    dojo_floor = create_dojo_floor()
    dojo_panel = create_dojo_panel()

    # Save dojo tiles
    for name, img in [
        ("dojo_wall", dojo_wall),
        ("dojo_floor", dojo_floor),
        ("dojo_panel", dojo_panel),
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
            "shogun_idle.png", "shogun_walk_a.png", "shogun_walk_b.png",
            "shogun_charge.png", "shogun_slash.png", "shogun_hurt.png",
            "shogun_down.png",
            "snow_sky.png", "snow_ground.png",
            "dojo_wall.png", "dojo_floor.png", "dojo_panel.png",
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

        for name in ["snow_sky", "snow_ground"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (32, 32):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        for name in ["dojo_wall", "dojo_floor", "dojo_panel"]:
            path = os.path.join(tmpdir, f"{name}.png")
            img = Image.open(path)
            if img.size != (32, 32):
                print(f"self-test FAIL: {name}.png has wrong size {img.size}")
                sys.exit(1)

        # Check color counts (should be <= 15 for sprite group)
        sprite_files = [f"{name}.png" for name in
                        ["tora_idle", "tora_walk_a", "tora_walk_b", "tora_leap",
                         "tora_breath", "tora_hurt", "tora_down", "tora_puff",
                         "shogun_idle", "shogun_walk_a", "shogun_walk_b",
                         "shogun_charge", "shogun_slash", "shogun_hurt", "shogun_down"]]

        # Load all sprite files and check combined color count (RGB only, ignore alpha)
        sprite_colors = set()
        for name in sprite_files:
            path = os.path.join(tmpdir, name)
            img = Image.open(path)
            pixels = []
            for y in range(img.height):
                for x in range(img.width):
                    pixel_data = img.getpixel((x, y))
                    # Only count non-transparent pixels
                    if pixel_data[3] >= 128:
                        pixels.append(tuple(pixel_data[:3]))
            sprite_colors.update(pixels)

        if len(sprite_colors) > 15:
            print(f"self-test FAIL: sprite images use {len(sprite_colors)} colors, max is 15")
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

        # Check dojo_panel uses only index 14 color for lit part
        panel_path = os.path.join(tmpdir, "dojo_panel.png")
        panel_img = Image.open(panel_path)

        # The panel should have dark background and red-lit section
        # Read non-transparent pixels from the right half (lit area)
        lit_pixels = set()
        for y in range(16, 32):
            for x in range(16, 32):
                pixel = panel_img.getpixel((x, y))
                if pixel[3] >= 128:
                    rgb = tuple(pixel[:3])
                    lit_pixels.add(rgb)

        # Check that all lit pixels are the same (index 14 color)
        if len(lit_pixels) != 1:
            print(f"self-test FAIL: dojo_panel's lit area has {len(lit_pixels)} different colors, expected 1")
            sys.exit(1)

        # Verify it's a red-ish color close to SHOGUN_HANEBI_RED
        expected_lit_color = SHOGUN_HANEBI_RED[:3]
        actual_lit_color = list(lit_pixels)[0][:3]
        if abs(actual_lit_color[0] - expected_lit_color[0]) > 10 or \
           abs(actual_lit_color[1] - expected_lit_color[1]) > 10 or \
           abs(actual_lit_color[2] - expected_lit_color[2]) > 10:
            print(f"self-test FAIL: dojo_panel's lit color is {actual_lit_color}, expected near {expected_lit_color}")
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
