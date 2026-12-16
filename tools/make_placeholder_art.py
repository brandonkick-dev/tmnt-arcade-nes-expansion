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
# Stage backgrounds: 32x32 blocks, one sheet a stage, in the order of the enums in custom/stages/*_map.h.
# Our own shapes. Each stage's blocks share one palette of at most 15 colours; every pixel is opaque.
# ---------------------------------------------------------------------------

# the side walls' floor edges run at 45 degrees where the game's walls are: this far into their block (measured)
RIGHT_EDGE = 10

SNOW = {"sky": (24, 32, 72), "star": (248, 248, 248), "far": (56, 72, 120), "far_lit": (248, 216, 120),
        "snow": (232, 240, 248), "snow_mid": (200, 216, 240), "snow_dark": (152, 176, 216), "bark": (88, 56, 40),
        "bark_dark": (56, 32, 24), "iron": (64, 72, 80), "lamp": (248, 232, 144), "wood": (168, 104, 56),
        "stone": (112, 120, 144), "ice": (136, 208, 240)}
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


def snow_blocks():
    c = SNOW
    sky, draw = canvas(32, 32, c["sky"])
    for x, y in ((5, 7), (21, 19), (28, 3)):
        draw.point((x, y), fill=c["star"])

    def skyline(heights):
        img = sky.copy()
        draw = ImageDraw.Draw(img)
        for n, top in enumerate(heights):
            draw.rectangle([n * 8, top, n * 8 + 7, 31], fill=c["far"])
            for y in range(top + 4, 28, 8):
                if (n + y) % 3 == 0:
                    draw.rectangle([n * 8 + 3, y, n * 8 + 4, y + 2], fill=c["far_lit"])
        return img

    skyline_a, skyline_b = skyline((14, 6, 18, 10)), skyline((8, 16, 4, 20))
    bank, draw = canvas(32, 32, c["far"])
    for x in (-8, 8, 24):
        draw.ellipse([x, 6, x + 23, 30], fill=c["snow_mid"])
        draw.ellipse([x + 3, 6, x + 19, 20], fill=c["snow"])
    draw.rectangle([0, 24, 31, 31], fill=c["snow_mid"])
    draw.line([0, 31, 31, 31], fill=c["snow_dark"])
    ground, draw = canvas(32, 32, c["snow"])
    for x, y in ((3, 6), (19, 3), (11, 18), (27, 24)):
        draw.line([x, y, x + 3, y], fill=c["snow_mid"])
    steps = ground.copy()
    draw = ImageDraw.Draw(steps)
    for x, y in ((4, 20), (14, 12), (22, 22)):
        draw.ellipse([x, y, x + 4, y + 2], fill=c["snow_dark"])
    side, draw = canvas(32, 32, c["stone"])
    for y in (7, 23):
        draw.line([0, y, 31, y], fill=c["iron"])
    for x, y in ((8, 8), (24, 24)):
        draw.line([x, y, x, y + 14], fill=c["iron"])

    def over_park(width, height):
        """The park behind an object standing on the floor's back edge: sky, the far skyline, the bank"""
        img, _ = canvas(width, height, c["sky"])
        for x in range(0, width, 32):
            for y in range(0, height - 64, 32):
                img.paste(sky, (x, y))
            if height >= 64:
                img.paste(skyline_a, (x, height - 64))
            img.paste(bank, (x, height - 32))
        return img

    tree = over_park(64, 128)
    draw = ImageDraw.Draw(tree)
    draw.rectangle([27, 40, 36, 124], fill=c["bark"])
    draw.rectangle([33, 40, 36, 124], fill=c["bark_dark"])
    for x, y, to_x, to_y in ((30, 70, 6, 36), (33, 56, 58, 22), (30, 48, 18, 8), (32, 84, 56, 62), (16, 52, 4, 54),
                             (46, 40, 60, 44)):
        draw.line([x, y, to_x, to_y], fill=c["bark"], width=4)
        draw.line([x, y - 3, to_x, to_y - 3], fill=c["snow"], width=1)
    lamp = over_park(32, 128)
    draw = ImageDraw.Draw(lamp)
    draw.rectangle([14, 28, 18, 122], fill=c["iron"])
    draw.rectangle([9, 118, 23, 125], fill=c["iron"])
    draw.polygon([(6, 16), (26, 16), (22, 30), (10, 30)], fill=c["lamp"])
    draw.polygon([(4, 16), (16, 6), (28, 16)], fill=c["iron"])
    draw.line([8, 11, 16, 5], fill=c["snow"], width=2)
    bench = over_park(64, 32)
    draw = ImageDraw.Draw(bench)
    draw.rectangle([4, 8, 59, 13], fill=c["wood"])
    draw.rectangle([4, 16, 59, 22], fill=c["wood"])
    draw.line([4, 7, 59, 7], fill=c["snow"], width=2)
    for x in (8, 52):
        draw.rectangle([x, 8, x + 3, 31], fill=c["iron"])
    gate, draw = canvas(64, 96, c["stone"])
    draw.rectangle([6, 12, 57, 95], fill=c["sky"])
    draw.ellipse([6, -4, 57, 28], fill=c["sky"])
    for x in range(8, 57, 12):
        draw.rectangle([x, 8, x + 2, 95], fill=c["iron"])
        draw.polygon([(x - 2, 10), (x + 1, 2), (x + 4, 10)], fill=c["iron"])
    draw.line([6, 34, 57, 34], fill=c["iron"], width=3)
    fountain = over_park(96, 64)
    draw = ImageDraw.Draw(fountain)
    draw.rectangle([6, 44, 89, 60], fill=c["stone"])
    draw.ellipse([6, 36, 89, 52], fill=c["ice"])
    draw.rectangle([44, 16, 51, 44], fill=c["stone"])
    draw.ellipse([32, 10, 63, 22], fill=c["ice"])
    for x in (34, 40, 55, 61):
        draw.line([x, 18, x, 30 + x % 7], fill=c["ice"], width=2)
    draw.line([6, 60, 89, 60], fill=c["iron"], width=2)

    return ([sky, skyline_a, skyline_b, bank, ground, steps, side,
             side_edge(bank, c["stone"], c["snow"]), side_edge(sky, c["stone"], c["snow"])]
            + edge_blocks(ground, c["stone"], c["snow_dark"])
            + cut(tree) + cut(lamp) + cut(bench) + cut(gate) + cut(fountain))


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
