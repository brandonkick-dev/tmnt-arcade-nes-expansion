/* Tests for the Snow Park map builder. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "snow_park_map.h"

static int failed = 0;

static void check(int got, int expected, const char *msg, int row, int col)
{
    if (got != expected) {
        printf("FAIL: %s row %d col %d (got 0x%X, expected 0x%X)\n", msg, row, col,
               (unsigned)got, (unsigned)expected);
        failed++;
    }
}

static void test_blocks(void)
{
    static uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES];
    static uint8_t floor_cells[SNOW_MAP_ROWS][16];
    static const int rows[] = { 0, 1, 31 };

    for (int r = 0; r < SNOW_MAP_ROWS; r++) {
        for (int i = 0; i < 16; i++) {
            floor_cells[r][i] = (uint8_t)(r * 7 + i);
        }
    }
    snow_map_build_blocks(blocks, (const uint8_t (*)[16])floor_cells);

    for (int n = 0; n < 3; n++) {
        int r = rows[n];
        const uint8_t *block = &blocks[r * SNOW_BLOCK_BYTES];
        check(block[0], SNOW_BLOCK_ATTR, "attribute", r, 0);
        for (int i = 0; i < 16; i++) {
            check(block[1 + i], (uint8_t)(r * 7 + i), "floor cell", r, i);
            check(block[17 + i], (r & 1) * 16 + i, "tile code", r, i);
        }
    }
}

static void test_map(void)
{
    static uint8_t map[SNOW_MAP_ROWS * SNOW_MAP_WIDTH];

    snow_map_build_map(map);

    /* Every cell holds the big-endian value row * SNOW_BLOCK_BYTES.
       This covers (0,0), (31,95) and everything between. */
    for (int r = 0; r < SNOW_MAP_ROWS; r++) {
        for (int c = 0; c < SNOW_MAP_COLS; c++) {
            const uint8_t *cell = &map[r * SNOW_MAP_WIDTH + c * 2];
            check((cell[0] << 8) | cell[1], r * SNOW_BLOCK_BYTES, "map cell", r, c);
        }
    }
}

int main(void)
{
    test_blocks();
    test_map();
    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
