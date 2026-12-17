#ifndef SNOW_PARK_MAP_H
#define SNOW_PARK_MAP_H

#include <stdint.h>
#include "stage_map.h"

/* SNOWY CENTRAL PARK's blocks, in the order tools/make_placeholder_art.py draws them into snow_blocks.png. The objects'
 * blocks are numbered from their first, row by row from the top left */
enum {
    SNOW_SKY, SNOW_LEDGE_A, SNOW_LEDGE_B, SNOW_HEDGE, SNOW_RAIL, SNOW_GROUND, SNOW_DIP,
    SNOW_SIDE, SNOW_EDGE_LOW, SNOW_EDGE_HIGH, SNOW_RIGHT_A, SNOW_RIGHT_B, SNOW_LEFT,
    SNOW_BED,                           /* 3 x 1: a raised snow bed with two bushes */
    SNOW_SIGN = SNOW_BED + 3,           /* 2 x 2 */
    SNOW_DOME = SNOW_SIGN + 4,          /* 1 x 1: the fixture on the rail beside the drill */
    SNOW_DRILL,                         /* 2 x 3: up out of the snow at the corridor's end, its door open */
    SNOW_DRILL_FOOT = SNOW_DRILL + 6,   /* 2 x 1: the broken floor before it */
    SNOW_BLOCKS = SNOW_DRILL_FOOT + 2
};

#define SNOW_DRILL_COL  53      /* the drill's left column */

void snow_map_build_blocks(uint8_t blocks[SNOW_BLOCKS * STAGE_BLOCK_BYTES]);
void snow_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2]);
void snow_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2]);

#endif /* SNOW_PARK_MAP_H */
