#include <stdio.h>
#include <stdint.h>
#include "dojo_map.h"
#include "stages/stage_dojo.h"

/* The Dojo's map (Task 3.5, 3.12): blocks of 17 bytes (no floor row), entries that are block offsets, the floor rows
   the layer's bottom (rows 48-51: the layer reads rows 55 down to 48), the panel columns over the hazard's strips */

static int failed = 0;

static void check(long got, long expected, const char *what, unsigned row, unsigned col)
{
    if (got != expected) {
        printf("FAIL: %s row %u col %u (got %ld, expected %ld)\n", what, row, col, got, expected);
        failed++;
    }
}

static uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES];
static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];

static unsigned entry(unsigned row, unsigned col)
{
    const uint8_t *cell = &map[row * DOJO_MAP_WIDTH + col * 2];
    return (unsigned)((cell[0] << 8) | cell[1]);
}

int main(void)
{
    dojo_map_build_blocks(blocks);
    dojo_map_build_map(map);

    /* sizes */
    check(DOJO_BLOCK_BYTES, 17, "block bytes", 0, 0);
    check(DOJO_MAP_WIDTH, DOJO_MAP_COLS * 2, "map width", 0, 0);
    check(DOJO_BLOCK_ATTR, 0xE9, "attribute: colour 7, bank slot 2, page 1", 0, 0);

    /* block bytes: the attribute, then the tile low bytes of the kind */
    for (unsigned k = 0; k < DOJO_BLOCKS; k++) {
        check(blocks[k * DOJO_BLOCK_BYTES], DOJO_BLOCK_ATTR, "attribute", 0, k);
        for (unsigned i = 0; i < 16; i++)
            check(blocks[k * DOJO_BLOCK_BYTES + 1 + i], DOJO_TILE_LOW + k * 16 + i, "tile low byte", i, k);
    }

    /* entries: wall outside the floor rows; in them floor, or panel in the panel columns (12-14 and 23-25: the layer
       starts 32 px in, so stage x 352-447 and 704-799 are layer x 384-479 and 736-831) */
    for (unsigned r = 0; r < DOJO_MAP_ROWS; r++) {
        for (unsigned c = 0; c < DOJO_MAP_COLS; c++) {
            const int in_floor = r >= 48 && r <= 51;
            const int panel_column = (c >= 12 && c <= 14) || (c >= 23 && c <= 25);
            const unsigned want = !in_floor ? 0 : panel_column ? 2 * DOJO_BLOCK_BYTES : DOJO_BLOCK_BYTES;

            check(entry(r, c), want, "entry", r, c);
        }
    }

    /* the panel columns are the hazard's strips: a column is a panel exactly where its stage x (layer x less 32) is a
       strip, at its first and last pixel */
    for (unsigned c = 1; c < DOJO_MAP_COLS; c++) {
        const fx_t first = FX((int)(c * 32) - 32), last = FX((int)(c * 32) - 32 + 31);
        const int panel = entry(49, c) == 2 * DOJO_BLOCK_BYTES;

        check(dojo_hazard_at(first), panel, "hazard at the column's first pixel", 49, c);
        check(dojo_hazard_at(last), panel, "hazard at the column's last pixel", 49, c);
    }

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
