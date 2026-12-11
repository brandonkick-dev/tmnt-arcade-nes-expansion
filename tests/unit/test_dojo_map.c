/* Tests for the Dojo map builder. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "dojo_map.h"

static int failed = 0;

static void check(int got, int expected, const char *msg, uint32_t row, uint32_t col)
{
    if (got != expected) {
        printf("FAIL: %s row %u col %u (got 0x%X, expected 0x%X)\n", msg, (unsigned)row, (unsigned)col,
               (unsigned)got, (unsigned)expected);
        failed++;
    }
}

static void test_sizes(void)
{
    static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];
    static uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES];

    /* Check that arrays fit */
    if (sizeof(map) < DOJO_MAP_ROWS * DOJO_MAP_WIDTH) {
        printf("FAIL: map too small\n");
        failed++;
    }
    if (sizeof(blocks) < DOJO_BLOCKS * DOJO_BLOCK_BYTES) {
        printf("FAIL: blocks too small\n");
        failed++;
    }

    dojo_map_build_blocks(blocks);
    dojo_map_build_map(map);
}

static void test_block_bytes(void)
{
    static uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES];

    dojo_map_build_blocks(blocks);

    for (uint32_t k = 0; k < DOJO_BLOCKS; k++) {
        check(blocks[k * DOJO_BLOCK_BYTES + 0], DOJO_BLOCK_ATTR,
               "attribute", 0, k);
        for (uint32_t i = 1; i <= 16; i++) {
            check((int)(unsigned char)blocks[k * DOJO_BLOCK_BYTES + i],
                   DOJO_TILE_LOW + k * 16 + (i - 1), "tile low", 0, k);
        }
    }
}

static void test_wall_rows(void)
{
    static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];

    dojo_map_build_map(map);

    /* Rows 0-15 should all reference block 0 (wall) */
    for (uint32_t r = 0; r < 16; r++) {
        for (uint32_t c = 0; c < DOJO_MAP_COLS; c++) {
            const uint8_t *cell = &map[r * DOJO_MAP_WIDTH + c * 2];
            check((cell[0] << 8) | cell[1], 0, "wall block", r, c);
        }
    }
}

static void test_floor_rows(void)
{
    static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];

    dojo_map_build_map(map);

    /* Rows 16-31 should reference block 1 (floor). Panel columns at row 16 are tested separately. */
    for (uint32_t r = 16; r < 32; r++) {
        for (uint32_t c = 0; c < DOJO_MAP_COLS; c++) {
            const uint8_t *cell = &map[r * DOJO_MAP_WIDTH + c * 2];
            uint16_t address = (cell[0] << 8) | cell[1];

            /* Panel columns use the panel block (offset 34) in every floor row; the rest the floor block (17) */
            if (((c >= 11 && c <= 13) || (c >= 22 && c <= 24))) {
                check(address, 2 * DOJO_BLOCK_BYTES, "panel block", r, c);
            } else {
                check(address, 1 * DOJO_BLOCK_BYTES, "floor block", r, c);
            }
        }
    }
}

static void test_panel_columns(void)
{
    /* Hazard strips: stage x 352-447 and 704-799 (96 px each = 3 cols of 32px)
       Map columns map to stage X based on column position. For row 16 (floor):
       - Column c maps approximately to stage_x = c * 32 + offset_at_row_16

       At row 16, the first column (c=0) maps to approximately stage_x=256.
       So panel columns are:
       - First hazard strip (352-447): columns where stage_x is in this range
       - Second hazard strip (704-799): columns where stage_x is in this range

       This gives columns 11-13 and 22-24 for the panel strips */

    static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];

    dojo_map_build_map(map);

    /* Check panel columns in row 16 (first floor row) */
    const uint32_t panel_cols[] = { 11, 12, 13, 22, 23, 24 };
    const uint32_t num_panel_cols = sizeof(panel_cols) / sizeof(panel_cols[0]);

    for (uint32_t i = 0; i < num_panel_cols; i++) {
        uint32_t col = panel_cols[i];
        const uint8_t *cell = &map[16 * DOJO_MAP_WIDTH + col * 2];
        uint16_t address = (cell[0] << 8) | cell[1];

        /* Should be panel block offset 34 */
        check(address, 2 * DOJO_BLOCK_BYTES, "panel block", 16, col);
    }

    /* The strips run the whole floor: the last row has them too */
    for (uint32_t i = 0; i < num_panel_cols; i++) {
        const uint8_t *cell = &map[31 * DOJO_MAP_WIDTH + panel_cols[i] * 2];
        check((cell[0] << 8) | cell[1], 2 * DOJO_BLOCK_BYTES, "panel block", 31, panel_cols[i]);
    }

    /* Check that non-panel columns in row 16 are floor */
    const uint32_t floor_cols[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14, 15, 16, 17, 18, 19, 20,
                                     21, 25, 26, 27, 28, 29, 30, 31 };
    const uint32_t num_floor_cols = sizeof(floor_cols) / sizeof(floor_cols[0]);

    for (uint32_t i = 0; i < num_floor_cols; i++) {
        uint32_t col = floor_cols[i];
        const uint8_t *cell = &map[16 * DOJO_MAP_WIDTH + col * 2];
        uint16_t address = (cell[0] << 8) | cell[1];

        /* Should be floor block offset 17 */
        check(address, 1 * DOJO_BLOCK_BYTES, "floor block", 16, col);
    }
}

static void test_valid_block_offsets(void)
{
    static uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH];

    dojo_map_build_map(map);

    /* Every entry should be a valid block offset (0, 17 or 34) */
    for (uint32_t r = 0; r < DOJO_MAP_ROWS; r++) {
        for (uint32_t c = 0; c < DOJO_MAP_COLS; c++) {
            const uint8_t *cell = &map[r * DOJO_MAP_WIDTH + c * 2];
            uint16_t address = (cell[0] << 8) | cell[1];

            if (address != 0 && address != DOJO_BLOCK_BYTES && address != 2 * DOJO_BLOCK_BYTES) {
                printf("FAIL: invalid block offset %u at row %u col %u\n",
                       (unsigned)address, (unsigned)r, (unsigned)c);
                failed++;
            }
        }
    }
}

int main(void)
{
    test_sizes();
    test_block_bytes();
    test_wall_rows();
    test_floor_rows();
    test_panel_columns();
    test_valid_block_offsets();

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
