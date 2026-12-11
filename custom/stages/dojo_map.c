#include "dojo_map.h"
#include <stddef.h>
#include <stdbool.h>

void dojo_map_build_blocks(uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES])
{
    for (uint32_t k = 0; k < DOJO_BLOCKS; k++) {
        /* Byte 0: attribute */
        blocks[k * DOJO_BLOCK_BYTES + 0] = DOJO_BLOCK_ATTR;

        /* Bytes 1-16: tile low bytes with block-specific offset and column index */
        for (uint32_t i = 1; i <= 16; i++) {
            /* spec: DOJO_TILE_LOW + k * 16 + i where i is 1..16, so use (i-1) for 0-based indexing */
            blocks[k * DOJO_BLOCK_BYTES + i] = DOJO_TILE_LOW + k * 16 + (i - 1);
        }
    }
}

void dojo_map_build_map(uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH])
{
    for (uint32_t r = 0; r < DOJO_MAP_ROWS; r++) {
        for (uint32_t c = 0; c < DOJO_MAP_COLS; c++) {
            uint8_t *cellp = &map[r * DOJO_MAP_WIDTH + c * 2];

            /*
             * Map address encoding: each cell points to a location in the blocks array.
             * Wall rows 0-15 all use address 0 (points to wall block's attr byte).
             * Floor rows 16-31 use shared address 16, except panel columns at row 16 only.
             * Panel columns are hazard strips: x=352-447 and x=704-799 (columns 11-13 and 22-24).
             * These panels appear ONLY in the dojo floor row (row 16), not all rows.
             */
            uint16_t address;

            if (r < 16) {
                /* Wall rows: always address 0 */
                address = 0x0000;
            } else if (r == 16 && ((c >= 11 && c <= 13) || (c >= 22 && c <= 24))) {
                /* Panel hazard columns at row 16 only */
                address = 0x0020;
            } else if (r == 16) {
                /* Floor row 16, non-hazard columns */
                address = 0x0010;
            } else {
                /* Floor rows 17-31: all use shared address 16 */
                address = 0x0010;
            }

            cellp[0] = (address >> 8) & 0xFF;
            cellp[1] = address & 0xFF;
        }
    }
}
