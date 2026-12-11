#ifndef DOJO_MAP_H
#define DOJO_MAP_H

#include <stdint.h>

#define DOJO_MAP_COLS    48
#define DOJO_MAP_ROWS    32
#define DOJO_MAP_WIDTH   (DOJO_MAP_COLS * 2)         /* bytes per row */
#define DOJO_BLOCK_BYTES 17                           /* attribute + 16 tile low bytes: no floor row */
#define DOJO_BLOCKS      3                            /* wall, floor, panel */
#define DOJO_BLOCK_ATTR  0x00                         /* provisional: Task 3.12 reads the real one from a stock dump */
#define DOJO_TILE_LOW    0x76                         /* code 0x3976's low byte */

void dojo_map_build_blocks(uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES]);
void dojo_map_build_map(uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH]);

#endif /* DOJO_MAP_H */
