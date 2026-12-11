#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "snow_park_map.h"

static void expect(uint8_t expr, const char *msg)
{
    if (!expr) {
        printf("FAIL: %s\n", msg);
    }
}

static void test_attribute(void)
{
    uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES];
    const uint8_t floor_cells[SNOW_MAP_ROWS][16] = {{0}};

    snow_map_build_blocks(blocks, floor_cells);

    for (uint32_t r = 0; r < SNOW_MAP_ROWS; r++) {
        expect(blocks[r * SNOW_BLOCK_BYTES + 0] == SNOW_BLOCK_ATTR,
               "attribute byte is 0xE4");
    }
}

static void test_floor_copy(void)
{
    uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES];
    const uint8_t floor_cells[SNOW_MAP_ROWS][16] = {
        [0] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
                 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00 },
        [31] = { 0xAB, 0xCD, 0xEF, 0x01, 0xFE, 0xDC, 0xBA, 0x98,
                  0x12, 0x34, 0x56, 0x78, 0x87, 0x65, 0x43, 0x21 },
    };

    snow_map_build_blocks(blocks, floor_cells);

    printf("floor_cells[0][15] = 0x%02X\n", floor_cells[0][15]);
    printf("floor_cells[31][15] = 0x%02X\n", floor_cells[31][15]);

    expect(blocks[0 + 1] == 0x11, "floor cell (0,0) matches");
    expect(blocks[0 + 15] == floor_cells[0][15], "floor cell (0,15) matches actual");
    expect(blocks[(SNOW_MAP_ROWS - 1) * SNOW_BLOCK_BYTES + 1] == floor_cells[31][0],
           "floor cell (31,0) matches actual");
    expect(blocks[(SNOW_MAP_ROWS - 1) * SNOW_BLOCK_BYTES + 15] == floor_cells[31][15],
           "floor cell (31,15) matches actual");

    printf("blocks[0+15]=0x%02X, expected 0x%02X\n", blocks[0 + 15], floor_cells[0][15]);
    printf("blocks[(31)*33+15]=0x%02X, expected 0x%02X\n",
           blocks[(SNOW_MAP_ROWS - 1) * SNOW_BLOCK_BYTES + 15], floor_cells[31][15]);
}

static void test_codes(void)
{
    uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES];
    const uint8_t floor_cells[SNOW_MAP_ROWS][16] = {{0}};

    snow_map_build_blocks(blocks, floor_cells);

    /* Per spec: tile codes are (r & 1) * 16 + i for each position i */
    /* Row 0 codes: row_bit=0, so code = 0*16 + i = i */
    expect(blocks[0 * SNOW_BLOCK_BYTES + 17] == 0, "row 0 col 0 code is 0");
    expect(blocks[0 * SNOW_BLOCK_BYTES + 25] == 8, "row 0 col 8 code is 8");
    expect(blocks[0 * SNOW_BLOCK_BYTES + 31] == 15, "row 0 col 15 code is 15");

    /* Row 1 codes: row_bit=1, so code = 1*16 + i = 16 + i */
    expect(blocks[1 * SNOW_BLOCK_BYTES + 17] == 16, "row 1 col 0 code is 16");
    expect(blocks[1 * SNOW_BLOCK_BYTES + 25] == 24, "row 1 col 8 code is 24");
    expect(blocks[1 * SNOW_BLOCK_BYTES + 31] == 31, "row 1 col 15 code is 31");

    /* Row 2: row_bit=0 again */
    expect(blocks[2 * SNOW_BLOCK_BYTES + 31] == 15, "row 2 col 15 code is 15");

    /* Row 31: row_bit=1 */
    expect(blocks[31 * SNOW_BLOCK_BYTES + 17] == 15, "row 31 col 0 code is 15");
    expect(blocks[31 * SNOW_BLOCK_BYTES + 25] == 23, "row 31 col 8 code is 23");
    expect(blocks[31 * SNOW_BLOCK_BYTES + 31] == 31, "row 31 col 15 code is 31");

    /* Print all codes for row 0 */
    printf("Row 0 codes: ");
    for (int i = 0; i < 16; i++) {
        printf("%d ", blocks[0 * SNOW_BLOCK_BYTES + 17 + i]);
    }
    printf("\n");

    /* Print all codes for row 1 */
    printf("Row 1 codes: ");
    for (int i = 0; i < 16; i++) {
        printf("%d ", blocks[1 * SNOW_BLOCK_BYTES + 17 + i]);
    }
    printf("\n");
}

static void test_map_bytes(void)
{
    uint8_t map[SNOW_MAP_ROWS * SNOW_MAP_WIDTH];
    snow_map_build_map(map);

    /* (row 0, col 0) -> address 0 = 0x0000 */
    expect(map[0] == 0x00 && map[1] == 0x00, "map byte at (0,0) is 0x0000");

    /* Check what we actually have vs expected for a few positions */
    uint8_t r = SNOW_MAP_ROWS - 1;
    uint8_t c = SNOW_MAP_COLS - 1;
    uint16_t address_31_95 = (uint16_t)(r * SNOW_BLOCK_BYTES);
    printf("Address at (31,95) should be %d = 0x%04X, got: map[%u]=0x%02X, map[%u]=0x%02X\n",
           address_31_95, address_31_95,
           r * SNOW_MAP_WIDTH + c, map[r * SNOW_MAP_WIDTH + c],
           r * SNOW_MAP_WIDTH + c + 1, map[r * SNOW_MAP_WIDTH + c + 1]);

    /* Row 5, col 10: address = 5*33=165=0x00A5 */
    expect(map[5 * SNOW_MAP_WIDTH + 10] == 0x00 && map[5 * SNOW_MAP_WIDTH + 11] == 0xA5,
           "map byte at (5,10) is 0x00A5");

    /* Row 10, col 50: address = 10*33=330=0x014E */
    expect(map[10 * SNOW_MAP_WIDTH + 50] == 0x01 && map[10 * SNOW_MAP_WIDTH + 51] == 0x4E,
           "map byte at (10,50) is 0x014E");

    /* Row 7, col 8: address = 7*33=231=0x00E7 */
    expect(map[7 * SNOW_MAP_WIDTH + 8] == 0x00 && map[7 * SNOW_MAP_WIDTH + 9] == 0xE7,
           "map byte at (7,8) is 0x00E7");

    /* Row 14, col 63: address = 14*33=462=0x01CE */
    expect(map[14 * SNOW_MAP_WIDTH + 63] == 0x01 && map[14 * SNOW_MAP_WIDTH + 64] == 0xCE,
           "map byte at (14,63) is 0x01CE");
}

static void run_all_tests(void)
{
    printf("=== Test suite for snow_park_map ===\n\n");

    test_attribute();
    printf("\n--- Attribute tests complete ---\n\n");

    test_floor_copy();
    printf("\n--- Floor copy tests complete ---\n\n");

    test_codes();
    printf("\n--- Code tests complete ---\n\n");

    test_map_bytes();
    printf("\n--- Map byte tests complete ---\n\n");
}

int main(void)
{
    run_all_tests();
    return 0;
}
