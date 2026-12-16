#ifndef DOJO_MAP_H
#define DOJO_MAP_H

#include <stdint.h>
#include "stage_map.h"

/* HIGH-TECH DOJO's blocks, in the order tools/make_placeholder_art.py draws them into dojo_blocks.png. The objects'
 * blocks are numbered from their first, row by row from the top left */
enum {
    DOJO_WALL, DOJO_BEAM, DOJO_TRIM, DOJO_MAT_A, DOJO_MAT_B,
    DOJO_SIDE, DOJO_EDGE_LOW, DOJO_EDGE_HIGH, DOJO_RIGHT_A, DOJO_RIGHT_B, DOJO_LEFT,
    DOJO_DOOR,                          /* 2 x 4: a sliding door */
    DOJO_BANNER = DOJO_DOOR + 8,        /* 1 x 3 */
    DOJO_RACK = DOJO_BANNER + 3,        /* 2 x 2 */
    DOJO_EXIT = DOJO_RACK + 4,          /* 2 x 3: the corridor's exit */
    DOJO_ENTRY = DOJO_EXIT + 6,         /* 2 x 3: the end room's doorway */
    DOJO_BLOCKS = DOJO_ENTRY + 6
};

void dojo_map_build_blocks(uint8_t blocks[DOJO_BLOCKS * STAGE_BLOCK_BYTES]);
void dojo_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2]);
void dojo_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2]);

#endif /* DOJO_MAP_H */
