#!/usr/bin/env python3
"""Sprite packer & palette quantizer for the TMNT port.

CLI::

    sprite_packer.py [-h] [--self-test] [-o OUT.json] [INPUT.png ...]

Functions:
    load_rgba(path) -> ndarray
    to_bgr555(rgb) -> int
    quantize(images) -> (palette, indexed_arrays)
"""

import sys
import json
import argparse
import numpy as np
from PIL import Image


# ---------------------------------------------------------------------------
# BGR555 helpers
# ---------------------------------------------------------------------------

def to_bgr555(rgb: tuple[int, int, int]) -> int:
    """Pack an (R,G,B) triplet (0-255) into a 16-bit BGR555 integer."""
    r, g, b = rgb
    return ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)


# ---------------------------------------------------------------------------
# Image loading
# ---------------------------------------------------------------------------

def load_rgba(path: str) -> np.ndarray:
    """Load *path* as a 2-D RGBA numpy array (height, width, 4)."""
    img = Image.open(path).convert("RGBA")
    return np.asarray(img, dtype=np.uint8)


# ---------------------------------------------------------------------------
# Quantization
# ---------------------------------------------------------------------------

def _snap_5bit(v: int) -> int:
    """Snap an 8-bit channel value to 5-bit precision."""
    return (v >> 3) << 3


def _snap_rgb(arr: np.ndarray) -> np.ndarray:
    """Snap the RGB channels of an RGBA image to 5 bits, return new array."""
    out = arr.copy()
    out[:, :, 0] = _snap_5bit(out[:, :, 0])
    out[:, :, 1] = _snap_5bit(out[:, :, 1])
    out[:, :, 2] = _snap_5bit(out[:, :, 2])
    return out


def quantize(images: list[np.ndarray]) -> tuple[list[int], list[np.ndarray]]:
    """Quantise a list of RGBA images to a shared <=16-colour palette.

    Returns
    -------
    palette : list[int]
        16 BGR555 integers.  palette[0] == 0 (transparent).
        Unused entries are 0.
    indexed_arrays : list[np.ndarray]
        One uint8 array per input image, containing palette indices.
        alpha < 128 pixels are assigned index 0.
    """
    # Collect all opaque pixels across every image, snap to 5-bit.
    opaque_blocks: list[np.ndarray] = []
    for arr in images:
        mask = arr[:, :, 3] >= 128
        if mask.any():
            opaque_blocks.append(_snap_rgb(arr)[mask])

    if not opaque_blocks:
        palette = [0] * 16
        indexed = [np.zeros(a.shape[:2], dtype=np.uint8) for a in images]
        return palette, indexed

    all_opaque = np.vstack(opaque_blocks)

    # Median cut to at most 15 colours.
    unique_colors = np.unique(all_opaque, axis=0)
    n_unique = len(unique_colors)

    if n_unique <= 15:
        palette_colors = unique_colors
    else:
        # Quantise via Pillow median cut to 15 colours.
        rgb_only = all_opaque[:, :3].astype(np.uint8)
        pil_img = Image.fromarray(rgb_only)
        reduced = pil_img.quantize(colors=15, method=Image.Quantize.MEDIANCUT)
        pal_data = reduced.getpalette()  # flat [R,G,B, ...]
        palette_colors = np.array(pal_data[:45], dtype=np.uint8).reshape(15, 3)

    # Sort for deterministic output; keep up to 15.
    palette_colors = np.unique(palette_colors, axis=0)[:15]

    # Snap palette entries to 5-bit so all distances match after input snapping.
    palette_colors = (palette_colors >> 3) << 3

    # Build lookup: snapped colour tuple -> 1-based palette index.
    colour_to_idx: dict[tuple[int, int, int], int] = {}
    for i, c in enumerate(palette_colors):
        colour_to_idx[tuple(c)] = i + 1

    # Build palette array (16 entries, index 0 = transparent = 0).
    palette = [0] * 16
    for col, idx in colour_to_idx.items():
        palette[idx] = to_bgr555(col)

    # Build a fast numpy lookup: stack palette colours, then use broadcasting
    # to find the closest match for each opaque pixel.
    pal_arr = np.array(palette_colors, dtype=np.int32)  # (n_pal, 3)

    def _map_to_palette(arr: np.ndarray) -> np.ndarray:
        """Map every pixel of *arr* to a palette index (uint8)."""
        h, w = arr.shape[:2]
        flat = arr.reshape(-1, 4).copy()  # (N, 4)
        # Snap RGB to 5-bit so distances are zero for palette colours.
        flat[:, :3] = (flat[:, :3] >> 3) << 3
        flat_rgb = flat[:, :3].astype(np.int32)  # (N, 3)
        out = np.zeros(flat.shape[0], dtype=np.uint8)

        # Opaque pixels: find the closest palette entry (exact match after snap).
        opaque = flat[:, 3] >= 128
        if opaque.any():
            # Compare every pixel against every palette colour.
            # (N, 1, 3) vs (1, n_pal, 3) -> (N, n_pal)
            diff = np.abs(flat_rgb[opaque][:, None, :] - pal_arr[None, :, :])
            dists = diff.sum(axis=2)  # (n_opaque, n_pal)
            best = np.argmin(dists, axis=1) + 1  # 1-based index
            out[np.flatnonzero(opaque)] = best

        return out.reshape(h, w)

    indexed: list[np.ndarray] = [_map_to_palette(arr) for arr in images]

    return palette, indexed


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def _build_atlas(images: list[np.ndarray], names: list[str]) -> dict:
    """Build a JSON atlas from quantised images."""
    palette, indexed = quantize(images)

    # Pack each indexed array into a hex string (2 hex digits per pixel).
    tile_hexes: list[str] = []
    for arr in indexed:
        tile_hexes.append("".join(f"{v:02x}" for v in arr.ravel()))

    return {
        "palette": palette,
        "frames": [
            {"name": names[i], "data": tile_hexes[i]}
            for i in range(len(names))
        ],
    }


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Sprite packer & palette quantizer for the TMNT port.")
    parser.add_argument("--self-test", action="store_true",
                        help="Run self-test and exit.")
    parser.add_argument("-o", "--output", type=str, default=None,
                        help="Write JSON atlas to this path.")
    parser.add_argument("inputs", nargs="*", default=[], metavar="INPUT.png",
                        help="PNG image files to pack.")
    args = parser.parse_args()

    if args.self_test:
        _run_self_test()
        return

    # Load all images.
    images: list[np.ndarray] = []
    names: list[str] = []
    for path in args.inputs:
        names.append(str(path))
        images.append(load_rgba(path))

    atlas = _build_atlas(images, names)

    if args.output:
        with open(args.output, "w") as f:
            json.dump(atlas, f, indent=2)
        print(f"atlas written to {args.output}")
    else:
        print(json.dumps(atlas, indent=2))


def _run_self_test() -> None:
    """Create a 64x64 RGBA image with 40 colours + transparent quadrant,
    quantise it, and verify constraints."""
    size = 64
    arr = np.zeros((size, size, 4), dtype=np.uint8)

    # Generate 40 distinct colours (skip alpha).
    colours = []
    for i in range(40):
        r = ((i * 7) % 256)
        g = ((i * 13) % 256)
        b = ((i * 31) % 256)
        colours.append((r, g, b))
        arr[:, :, 0] = r
        arr[:, :, 1] = g
        arr[:, :, 2] = b
        arr[:, :, 3] = 255

    # Overwrite some areas with distinct colours so we really have 40.
    row = 0
    for ci, (r, g, b) in enumerate(colours):
        y_start = ci * (size // 40)
        y_end = y_start + (size // 40)
        if y_end <= size:
            arr[y_start:y_end, :, 0] = r
            arr[y_start:y_end, 1:3, 1] = g
            arr[y_start:y_end, 1:3, 2] = b

    # Set the top-left 16x16 quadrant fully transparent.
    arr[:16, :16, 3] = 0

    palette, indexed = quantize([arr])

    # Check 1: max index <= 15
    max_idx = int(np.max(indexed[0]))
    if max_idx > 15:
        print(f"self-test FAIL: max index {max_idx} > 15")
        sys.exit(1)

    # Check 2: transparent quadrant is all 0
    if not np.all(indexed[0][:16, :16] == 0):
        print("self-test FAIL: transparent quadrant is not all 0")
        sys.exit(1)

    # Check 3: no opaque pixel maps to 0
    opaque_mask = arr[:, :, 3] >= 128
    opaque_indices = indexed[0][opaque_mask]
    if np.any(opaque_indices == 0):
        print("self-test FAIL: opaque pixel maps to index 0")
        sys.exit(1)

    # Check 4: palette[0] == 0
    if palette[0] != 0:
        print("self-test FAIL: palette[0] != 0")
        sys.exit(1)

    print("self-test OK")


if __name__ == "__main__":
    main()
