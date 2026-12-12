#ifndef DOJO_MAP_H
#define DOJO_MAP_H

#include <stdint.h>

#define DOJO_MAP_COLS    48
#define DOJO_MAP_ROWS    56                           /* the layer reads rows 55 (screen top) down to 48 (its bottom): y_page 7 */
#define DOJO_FLOOR_FIRST 48                           /* rows 48-51 the floor, 52-55 and below 48 the wall */
#define DOJO_FLOOR_LAST  51
#define DOJO_MAP_WIDTH   (DOJO_MAP_COLS * 2)         /* bytes per row */
#define DOJO_BLOCK_BYTES 17                           /* attribute + 16 tile low bytes: no floor row */
#define DOJO_BLOCKS      3                            /* wall, floor, panel */
#define DOJO_BLOCK_ATTR  0xE9                         /* colour 7 (palette 752), bank slot 2 (the Technodrome's bank 7) and page 1: code 0x3900 + low byte (measured, Task 3.12) */
#define DOJO_TILE_LOW    0x76                         /* code 0x3976's low byte */

void dojo_map_build_blocks(uint8_t blocks[DOJO_BLOCKS * DOJO_BLOCK_BYTES]);
void dojo_map_build_map(uint8_t map[DOJO_MAP_ROWS * DOJO_MAP_WIDTH]);

#endif /* DOJO_MAP_H */
