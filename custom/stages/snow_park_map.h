#ifndef SNOW_PARK_MAP_H
#define SNOW_PARK_MAP_H

#include <stdint.h>
#include "stage_map.h"

/* SNOWY CENTRAL PARK's blocks, in the order tools/make_placeholder_art.py draws them into snow_blocks.png. The objects'
 * blocks are numbered from their first, row by row from the top left */
enum {
    SNOW_SKY, SNOW_SKYLINE_A, SNOW_SKYLINE_B, SNOW_BANK, SNOW_GROUND, SNOW_STEPS,
    SNOW_SIDE, SNOW_EDGE_LOW, SNOW_EDGE_HIGH, SNOW_RIGHT_A, SNOW_RIGHT_B, SNOW_LEFT,
    SNOW_TREE,                          /* 2 x 4 */
    SNOW_LAMP = SNOW_TREE + 8,          /* 1 x 4 */
    SNOW_BENCH = SNOW_LAMP + 4,         /* 2 x 1 */
    SNOW_GATE = SNOW_BENCH + 2,         /* 2 x 3: the corridor's exit */
    SNOW_FOUNTAIN = SNOW_GATE + 6,      /* 3 x 2: in the end room */
    SNOW_BLOCKS = SNOW_FOUNTAIN + 6
};

void snow_map_build_blocks(uint8_t blocks[SNOW_BLOCKS * STAGE_BLOCK_BYTES]);
void snow_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2]);
void snow_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2]);

#endif /* SNOW_PARK_MAP_H */
