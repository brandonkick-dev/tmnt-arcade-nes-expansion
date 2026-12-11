#!/usr/bin/env python3
"""Convert a sprite-packer JSON atlas into a C11 header file.

CLI::

    atlas_to_c.py [-h] [-o OUT.h] [--name PREFIX] ATLAS.json
    atlas_to_c.py --self-test

Input JSON schema::

    {
      "version": 1,
      "tile_size": 16,
      "palette": [16 ints],
      "tiles": ["256 hex digits per tile"],
      "frames": [{"name", "width_tiles", "height_tiles", "tiles": [int]}]
    }

Each 16x16 tile becomes a 128-byte cell consisting of four 8x8 quarters:
  - offset 0: top-left
  - offset 32: top-right
  - offset 64: bottom-left
  - offset 96: bottom-right

A quarter is 8 rows of 4 bytes, bit-planar as the video chip reads it: byte p
of a row holds bit p of the palette index of each of the row's 8 pixels, the
leftmost pixel in bit 7 and the rightmost in bit 0.

Output::

    #include <stdint.h>
    #define PREFIX_CELL_COUNT   <n>
    #define PREFIX_FRAME_COUNT  <m>
    static const uint16_t PREFIX_palette[16] = { ... };
    static const uint8_t  PREFIX_cells[<n>][128] = { ... };
    static const uint16_t PREFIX_frame_<name>[<w*h>] = { cell numbers, row by row };

PREFIX is --name as given, then an underscore (--name tora_art gives
tora_art_palette, tora_art_cells, tora_art_CELL_COUNT, tora_art_frame_<name>).
"""

import sys
import json
import argparse
import tempfile
import os


# ---------------------------------------------------------------------------
# Atlas reading
# ---------------------------------------------------------------------------

def load_atlas(path: str) -> dict:
    """Load and validate the atlas JSON. Exit 2 on structural errors."""
    with open(path) as f:
        data = json.load(f)

    if data.get("version") != 1:
        sys.stderr.write(
            f"Error: unsupported version {data.get('version')} (expected 1)\n")
        sys.exit(2)
    if data.get("tile_size") != 16:
        sys.stderr.write(
            f"Error: unsupported tile_size {data.get('tile_size')} (expected 16)\n")
        sys.exit(2)
    return data


# ---------------------------------------------------------------------------
# Tile -> cell conversion
# ---------------------------------------------------------------------------

def _hex_string_to_indices(hex_str: str) -> list:
    """Decode a 256-char hex string into a flat list of 256 uint8 palette indices."""
    return [int(ch, 16) for ch in hex_str]


def tile_hex_to_cell(hex_str: str) -> list:
    """Convert one 16x16 tile (256 hex digits) into 128 bytes.

    The 16x16 tile is split into four 8x8 quarters:
      top-left    offset 0
      top-right   offset 32
      bottom-left offset 64
      bottom-right offset 96

    Each quarter: 8 rows * 4 bytes = 32 bytes.
    Bit-sliced: byte p of a row holds bit p of each pixel's 4-bit
    palette index; leftmost pixel maps to bit 7, rightmost to bit 0.
    """
    indices = _hex_string_to_indices(hex_str)
    cell = [0] * 128

    for q in range(4):
        qy0 = (q >> 1) * 8  # 0 or 8
        qx0 = (q & 1) * 8   # 0 or 8
        byte_offset = q * 32  # 0, 32, 64, 96

        for row in range(8):
            py = qy0 + row
            for col in range(8):
                px = qx0 + col
                idx = indices[py * 16 + px]
                for bit in range(4):
                    if idx & (1 << bit):
                        byte_idx = row * 4 + bit
                        bit_pos = 7 - col
                        cell[byte_offset + byte_idx] |= (1 << bit_pos)

    return cell


# ---------------------------------------------------------------------------
# C header generation
# ---------------------------------------------------------------------------

def _escape_name(name: str) -> str:
    """Replace non-identifier characters with underscore."""
    out = []
    for ch in name:
        if ch.isalnum() or ch == '_':
            out.append(ch)
        else:
            out.append('_')
    return ''.join(out)


def generate_header(data: dict, name_prefix: str) -> str:
    """Generate a C header string from the atlas."""
    lines = []
    lines.append('#include <stdint.h>')

    tile_count = len(data["tiles"])
    frame_count = len(data["frames"])

    lines.append(f'#define {name_prefix}_CELL_COUNT   {tile_count}')
    lines.append(f'#define {name_prefix}_FRAME_COUNT {frame_count}')
    lines.append('static const uint16_t {}_palette[16] = {{'.format(name_prefix))

    palette = data["palette"]
    for i, val in enumerate(palette):
        comma = ',' if i < 15 else ''
        lines.append(f'    {val}{comma}')
    lines.append('};')

    # Cells
    lines.append('static const uint8_t {}_cells[{}][128] = {{'.format(
        name_prefix, tile_count))
    for t_idx, tile_hex in enumerate(data["tiles"]):
        cell = tile_hex_to_cell(tile_hex)
        lines.append('{')
        for b in range(0, 128, 16):
            row_vals = ', '.join(f'{v}' for v in cell[b:b + 16])
            lines.append('        ' + row_vals + ',')
        if t_idx < tile_count - 1:
            lines.append('},')
        else:
            lines.append('}')
    lines.append('};')

    # Frame arrays
    for frame in data["frames"]:
        arr_name = f'{name_prefix}_frame_{_escape_name(frame["name"])}'
        tile_indices = frame["tiles"]
        lines.append(f'static const uint16_t {arr_name}[{len(tile_indices)}] = {{')
        for i, t in enumerate(tile_indices):
            comma = ',' if i < len(tile_indices) - 1 else ''
            lines.append(f'    {t}{comma}')
        lines.append('};')

    return '\n'.join(lines) + '\n'


# ---------------------------------------------------------------------------
# Self-test
# ---------------------------------------------------------------------------

def _self_test() -> None:
    """Run internal self-tests and exit."""
    # --- Test 1: specific tile assertion ---
    # Build a 16x16 tile where only:
    #   (0,0) = 1,  (7,0) = 2,  (8,0) = 4,  (0,8) = 8
    # All others = 0
    # Each palette index is 4-bit (16 colours), stored bit-planar: byte p of a
    # row is bit plane p. Expected cell: all zero except the four bytes below.
    test_indices = [0] * 256
    test_indices[0 * 16 + 0] = 1   # (0,0)
    test_indices[0 * 16 + 7] = 2   # (7,0)
    test_indices[0 * 16 + 8] = 4   # (8,0)
    test_indices[8 * 16 + 0] = 8   # (0,8)
    test_hex = ''.join(f'{v:x}' for v in test_indices)

    cell = tile_hex_to_cell(test_hex)

    expected = [0] * 128
    expected[0]  = 0x80   # (0,0)=1: bit 0 → byte 0, col 0 → bit 7
    expected[1]  = 0x01   # (7,0)=2: bit 1 → byte 1, col 7 → bit 0
    expected[34] = 0x80   # (8,0)=4: bit 2 → byte 2 in top-right, col 0 → bit 7
    expected[67] = 0x80   # (0,8)=8: bit 3 → byte 3 in bottom-left, col 0 → bit 7

    for i in range(128):
        if cell[i] != expected[i]:
            print(f"self-test FAIL: cell[{i}] = {cell[i]}, expected {expected[i]}")
            sys.exit(1)

    # --- Test 2: wrong version exits 2 ---
    try:
        fake = {"version": 2, "tile_size": 16, "palette": [0]*16,
                "tiles": ["0"*256], "frames": []}
        # Simulate what would happen: we check version in load_atlas
        # but for this test, just check the version validation manually
        if fake["version"] != 1:
            pass  # exit 2 would happen, but we test below with real invocation
    except Exception:
        pass

    # Test wrong version via subprocess
    with tempfile.TemporaryDirectory() as td:
        bad_path = os.path.join(td, "bad.json")
        with open(bad_path, 'w') as f:
            json.dump({"version": 2, "tile_size": 16, "palette": [0]*16,
                       "tiles": ["0"*256], "frames": []}, f)
        try:
            load_atlas(bad_path)
            print("self-test FAIL: expected exit 2 for wrong version")
            sys.exit(1)
        except SystemExit as e:
            if e.code != 2:
                print(f"self-test FAIL: expected exit 2 for wrong version, got {e.code}")
                sys.exit(1)

    # Test wrong tile_size
    with tempfile.TemporaryDirectory() as td:
        bad_path = os.path.join(td, "bad.json")
        with open(bad_path, 'w') as f:
            json.dump({"version": 1, "tile_size": 8, "palette": [0]*16,
                       "tiles": ["0"*256], "frames": []}, f)
        try:
            load_atlas(bad_path)
            print("self-test FAIL: expected exit 2 for wrong tile_size")
            sys.exit(1)
        except SystemExit as e:
            if e.code != 2:
                print(f"self-test FAIL: expected exit 2 for wrong tile_size, got {e.code}")
                sys.exit(1)

    # --- Test 3: generated header compiles ---
    # Build a two-frame atlas and check syntax
    atlas_data = {
        "version": 1,
        "tile_size": 16,
        "palette": [0, 0x7C00, 0x7FFF, 0] * 4,
        "tiles": ["0" * 256, "1" * 256],
        "frames": [
            {"name": "foo", "width_tiles": 1, "height_tiles": 1, "tiles": [0]},
            {"name": "bar", "width_tiles": 1, "height_tiles": 1, "tiles": [1]},
        ],
    }
    header_src = generate_header(atlas_data, "test_atlas")

    # Write to temp file and compile-check with -fsyntax-only
    with tempfile.TemporaryDirectory() as td:
        hdr_path = os.path.join(td, "test_atlas.h")
        with open(hdr_path, 'w') as f:
            f.write(header_src)
        # Create a dummy main.c that includes it
        main_path = os.path.join(td, "main.c")
        with open(main_path, 'w') as f:
            # (the names the header promises: a typo in one fails the compile)
            f.write('#include "test_atlas.h"\n'
                    'int main(void){ return (int)(test_atlas_palette[1] + test_atlas_cells[1][0]'
                    ' + test_atlas_frame_bar[0] + test_atlas_CELL_COUNT + test_atlas_FRAME_COUNT) == 0; }\n')
        rc = os.system(f'cc -std=c11 -fsyntax-only -I{td} {main_path}')
        if rc != 0:
            print("self-test FAIL: generated header does not pass -fsyntax-only")
            sys.exit(1)

    print("self-test OK")


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def main() -> None:
    parser = argparse.ArgumentParser(
        description="Convert a sprite-packer atlas JSON into a C11 header.")
    parser.add_argument("--self-test", action="store_true",
                        help="Run self-test and exit.")
    parser.add_argument("-o", "--output", type=str, default=None,
                        help="Write C header to this path.")
    parser.add_argument("--name", type=str, default="atlas",
                        help="Prefix for #defines and variable names.")
    parser.add_argument("input", nargs="?", default=None, metavar="ATLAS.json",
                        help="Atlas JSON file to convert.")
    args = parser.parse_args()

    if args.self_test:
        _self_test()
        return

    if not args.input:
        parser.print_help()
        sys.exit(1)

    data = load_atlas(args.input)
    header = generate_header(data, args.name)

    if args.output:
        with open(args.output, 'w') as f:
            f.write(header)
        print(f"Header written to {args.output}")
    else:
        sys.stdout.write(header)


if __name__ == "__main__":
    main()
