#ifndef SNOW_PARK_MAP_H
#define SNOW_PARK_MAP_H

#include <stdint.h>

#define SNOW_MAP_COLS    96
#define SNOW_MAP_ROWS    32
#define SNOW_MAP_WIDTH   (SNOW_MAP_COLS * 2)           /* bytes per map row */
#define SNOW_BLOCK_BYTES 33
#define SNOW_BLOCK_ATTR  0xE4

void snow_map_build_blocks(uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES],
                            const uint8_t floor_cells[SNOW_MAP_ROWS][16]);
void snow_map_build_map(uint8_t map[SNOW_MAP_ROWS * SNOW_MAP_WIDTH]);

#endif /* SNOW_PARK_MAP_H */
