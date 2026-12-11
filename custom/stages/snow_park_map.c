#include "snow_park_map.h"
#include <stddef.h>

void snow_map_build_blocks(uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES],
                            const uint8_t floor_cells[SNOW_MAP_ROWS][16])
{
    for (uint32_t r = 0; r < SNOW_MAP_ROWS; r++) {
        /* Byte 0: attribute */
        blocks[r * SNOW_BLOCK_BYTES + 0] = SNOW_BLOCK_ATTR;

        /* Bytes 1-16: floor cells copy */
        for (uint32_t c = 0; c < 16; c++) {
            blocks[r * SNOW_BLOCK_BYTES + 1 + c] = floor_cells[r][c];
        }

        /* Bytes 17-32: tile codes (row-major order) */
        for (uint32_t i = 0; i < 16; i++) {
            uint8_t row_bit = (r & 1);       /* alternate between even/odd rows */
            blocks[r * SNOW_BLOCK_BYTES + 17 + i] = row_bit * 16 + i;
        }
    }
}

void snow_map_build_map(uint8_t map[SNOW_MAP_ROWS * SNOW_MAP_WIDTH])
{
    for (uint32_t r = 0; r < SNOW_MAP_ROWS; r++) {
        for (uint32_t c = 0; c < SNOW_MAP_COLS; c++) {
            uint16_t address = (uint16_t)(r * SNOW_BLOCK_BYTES);
            map[r * SNOW_MAP_WIDTH + c * 2] = (address >> 8) & 0xFF;  /* high byte */
            map[r * SNOW_MAP_WIDTH + c * 2 + 1] = address & 0xFF;     /* low byte */
        }
    }
}
