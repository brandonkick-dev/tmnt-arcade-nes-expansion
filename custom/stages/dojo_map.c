#include "dojo_map.h"

static const stage_map_ends ends = { DOJO_SIDE, DOJO_EDGE_LOW, DOJO_EDGE_HIGH, DOJO_RIGHT_A, DOJO_RIGHT_B, DOJO_LEFT };

void dojo_map_build_blocks(uint8_t blocks[DOJO_BLOCKS * STAGE_BLOCK_BYTES])
{
    stage_map_blocks(blocks, DOJO_BLOCKS);
}

/* The hall: mats, the trim at the foot of the wall, wall panels, a beam along the top */
static void hall(uint8_t *map, unsigned cols)
{
    for (unsigned col = 0; col < cols; col++) {
        for (unsigned row = 0; row < STAGE_FLOOR_ROWS; row++)
            stage_map_set(map, cols, col, row, (col / 2 + row) % 2 == 0 ? DOJO_MAT_A : DOJO_MAT_B);
        stage_map_set(map, cols, col, 3, DOJO_TRIM);
        for (unsigned row = 4; row < STAGE_MAP_ROWS; row++)
            stage_map_set(map, cols, col, row, row == 6 ? DOJO_BEAM : DOJO_WALL);
    }
}

void dojo_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2])
{
    const unsigned cols = STAGE_CORRIDOR_COLS;

    hall(map, cols);
    for (unsigned col = 3; col < STAGE_CORRIDOR_WALL_COL - 3; col += 12)    /* (3, 15, 27, 39, 51) */
        stage_map_put(map, cols, col, 6, DOJO_DOOR, 2, 4);
    for (unsigned col = 7; col < STAGE_CORRIDOR_WALL_COL - 1; col += 6)     /* (7, 13, ... 55) */
        stage_map_put(map, cols, col, 6, DOJO_BANNER, 1, 3);
    stage_map_put(map, cols, 9, 4, DOJO_RACK, 2, 2);
    stage_map_put(map, cols, 33, 4, DOJO_RACK, 2, 2);
    stage_map_put(map, cols, 45, 4, DOJO_RACK, 2, 2);
    stage_map_right_wall(map, cols, STAGE_CORRIDOR_WALL_COL, &ends);
    stage_map_put(map, cols, STAGE_CORRIDOR_WALL_COL, 5, DOJO_EXIT, 2, 3);
}

void dojo_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2])
{
    const unsigned cols = STAGE_ROOM_COLS;

    hall(map, cols);
    stage_map_put(map, cols, 5, 4, DOJO_RACK, 2, 2);
    stage_map_put(map, cols, 8, 6, DOJO_BANNER, 1, 3);
    stage_map_put(map, cols, 9, 6, DOJO_BANNER, 1, 3);
    stage_map_left_wall(map, cols, STAGE_ROOM_LEFT_COL, &ends);
    stage_map_right_wall(map, cols, STAGE_ROOM_WALL_COL, &ends);
    stage_map_put(map, cols, STAGE_ROOM_WALL_COL, 5, DOJO_ENTRY, 2, 3);
}
