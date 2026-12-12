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

            /* Entry: offset of a block from the blocks array (blocks are DOJO_BLOCK_BYTES apart).
             * Wall above and below the floor rows; the floor rows, except the panel block in the hazard strips
             * (stage x 352-447 and 704-799: columns 12-14 and 23-25 of 32 px: the layer starts 32 px in, 0x2000). */
            uint16_t address;

            if (r < DOJO_FLOOR_FIRST || r > DOJO_FLOOR_LAST) {
                address = 0 * DOJO_BLOCK_BYTES;
            } else if ((c >= 12 && c <= 14) || (c >= 23 && c <= 25)) {
                address = 2 * DOJO_BLOCK_BYTES;
            } else {
                address = 1 * DOJO_BLOCK_BYTES;
            }

            cellp[0] = (address >> 8) & 0xFF;
            cellp[1] = address & 0xFF;
        }
    }
}
