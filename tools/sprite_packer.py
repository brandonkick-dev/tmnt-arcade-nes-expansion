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
import tempfile
import os
from pathlib import Path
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
            opaque_blocks.append(_snap_rgb(arr)[mask][:, :3])

    if not opaque_blocks:
        palette = [0] * 16
        indexed = [np.zeros(a.shape[:2], dtype=np.uint8) for a in images]
        return palette, indexed

    all_opaque = np.vstack(opaque_blocks)
    palette_colors = np.unique(all_opaque, axis=0)

    if len(palette_colors) > 15:
        # Median cut over a 1-pixel-high RGB image of the opaque pixels.
        pil_img = Image.fromarray(all_opaque.reshape(1, -1, 3))
        reduced = pil_img.quantize(colors=15, method=Image.Quantize.MEDIANCUT)
        pal_data = np.array(reduced.getpalette(), dtype=np.uint8).reshape(-1, 3)
        used = pal_data[np.unique(np.asarray(reduced))]
        # Snap before dedup: two averages may land on the same 5-bit colour.
        palette_colors = np.unique((used >> 3) << 3, axis=0)

    # Palette array (16 entries, index 0 = transparent = 0).
    palette = [0] * 16
    for i, c in enumerate(palette_colors):
        # int(): shifting numpy uint8 values would overflow.
        palette[i + 1] = to_bgr555(tuple(int(v) for v in c))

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
    """Build a JSON atlas from quantised images.

    The atlas contains a shared 16‑color palette, a deduplicated list of
    16×16 tiles (as hex strings) and frame metadata describing how the
    original images are assembled from those tiles.
    """
    palette, indexed = quantize(images)

    # Map hex string -> tile index. Tile 0 is always the fully transparent tile.
    tiles_map: dict[str, int] = {}
    tiles_list: list[str] = []
    empty_tile = "0" * 256
    tiles_map[empty_tile] = 0
    tiles_list.append(empty_tile)

    frames: list[dict] = []
    for idx_arr, name in zip(indexed, names):
        h, w = idx_arr.shape
        if h % 16 != 0 or w % 16 != 0:
            sys.stderr.write(f"Error: input {name} width or height not multiple of 16\n")
            sys.exit(2)
        w_tiles = w // 16
        h_tiles = h // 16
        frame_tiles: list[int] = []
        for y_tile in range(h_tiles):
            for x_tile in range(w_tiles):
                tile = idx_arr[y_tile * 16 : (y_tile + 1) * 16, x_tile * 16 : (x_tile + 1) * 16]
                hex_str = "".join(f"{v:01x}" for v in tile.ravel())
                if hex_str not in tiles_map:
                    tiles_map[hex_str] = len(tiles_list)
                    tiles_list.append(hex_str)
                frame_tiles.append(tiles_map[hex_str])
        frames.append(
            {
                "name": name,
                "width_tiles": w_tiles,
                "height_tiles": h_tiles,
                "tiles": frame_tiles,
            }
        )

    return {
        "version": 1,
        "tile_size": 16,
        "palette": palette,
        "tiles": tiles_list,
        "frames": frames,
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
        image = load_rgba(path)
        height, width = image.shape[:2]
        if width % 16 or height % 16:
            sys.stderr.write(f"Error: {path}: {width}x{height} is not a multiple of 16\n")
            sys.exit(2)
        names.append(Path(path).stem)
        images.append(image)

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

    # Check 5: exact BGR555 values when no reduction is needed.
    exact = np.zeros((16, 16, 4), dtype=np.uint8)
    exact[:, :, 3] = 255
    exact[:8, :, :3] = (255, 255, 255)
    exact[8:, :, :3] = (0, 0, 255)
    exact_palette, _ = quantize([exact])
    if sorted(exact_palette[1:3]) != [0x7C00, 0x7FFF]:
        print(f"self-test FAIL: wrong BGR555 palette {exact_palette}")
        sys.exit(1)

    # Check 6: more than 15 colours keeps colour (not grey) and no empty slot is used.
    many = np.zeros((16, 16, 4), dtype=np.uint8)
    many[:, :, 3] = 255
    many[:, :, 0] = np.arange(16, dtype=np.uint8)[None, :] * 16
    many[:, :, 1] = np.arange(16, dtype=np.uint8)[:, None] * 16
    many_palette, many_indexed = quantize([many])
    colours_used = [many_palette[i] for i in np.unique(many_indexed[0])]
    if len(set(colours_used)) != len(colours_used) or all(
            (c & 31) == ((c >> 5) & 31) == (c >> 10) for c in colours_used):
        print(f"self-test FAIL: bad reduced palette {many_palette}")
        sys.exit(1)

    # Atlas self-test: 64x64 image with repeated opaque 16x16 pattern and bottom 16 rows transparent
    meta_arr = np.zeros((64,64,4), dtype=np.uint8)
    # opaque color red
    meta_arr[:, :, 0] = 255
    meta_arr[:, :, 1] = 0
    meta_arr[:, :, 2] = 0
    meta_arr[:, :, 3] = 255
    # transparent bottom rows
    meta_arr[48:, :, 3] = 0

    atlas_meta = _build_atlas([meta_arr], ["meta"])
    if len(atlas_meta["tiles"]) != 2:
        print("self-test FAIL: atlas tiles count != 2")
        sys.exit(1)
    frame_tiles = atlas_meta["frames"][0]["tiles"]
    if len(frame_tiles) != 16:
        print("self-test FAIL: frame tiles count != 16")
        sys.exit(1)

    # Reject non-multiple-of-16 image
    bad_arr = np.zeros((16,20,4), dtype=np.uint8)
    bad_arr[:, :, 0] = 255
    bad_arr[:, :, 1] = 0
    bad_arr[:, :, 2] = 0
    bad_arr[:, :, 3] = 255
    try:
        _build_atlas([bad_arr], ["bad"])
        print("self-test FAIL: expected exit code 2 for bad image")
        sys.exit(1)
    except SystemExit as e:
        if e.code != 2:
            print(f"self-test FAIL: unexpected exit code {e.code} for bad image")
            sys.exit(1)

    # Round-trip atlas JSON
    with tempfile.TemporaryDirectory() as td:
        atlas_path = os.path.join(td, "atlas.json")
        with open(atlas_path, "w") as f:
            json.dump(atlas_meta, f, indent=2)
        with open(atlas_path, "r") as f:
            atlas_loaded = json.load(f)
        # reconstruct indexed image
        def reconstruct_indexed(atlas):
            frame = atlas["frames"][0]
            w_tiles, h_tiles = frame["width_tiles"], frame["height_tiles"]
            tile_hexes = atlas["tiles"]
            tile_indices = frame["tiles"]
            indexed = np.zeros((h_tiles*16, w_tiles*16), dtype=np.uint8)
            for i, idx in enumerate(tile_indices):
                hex_str = tile_hexes[idx]
                pix = [int(ch, 16) for ch in hex_str]
                tile_arr = np.array(pix, dtype=np.uint8).reshape(16,16)
                y = (i // w_tiles) * 16
                x = (i % w_tiles) * 16
                indexed[y:y+16, x:x+16] = tile_arr
            return indexed
        indexed_rebuilt = reconstruct_indexed(atlas_loaded)
        if not np.array_equal(indexed_rebuilt, quantize([meta_arr])[1][0]):
            print("self-test FAIL: round-trip indexed image mismatch")
            sys.exit(1)
    print("self-test OK")


if __name__ == "__main__":
    main()
