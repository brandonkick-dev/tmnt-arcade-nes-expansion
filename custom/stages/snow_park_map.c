#include "snow_park_map.h"

static const stage_map_ends ends = { SNOW_SIDE, SNOW_EDGE_LOW, SNOW_EDGE_HIGH, SNOW_RIGHT_A, SNOW_RIGHT_B, SNOW_LEFT };

void snow_map_build_blocks(uint8_t blocks[SNOW_BLOCKS * STAGE_BLOCK_BYTES])
{
    stage_map_blocks(blocks, SNOW_BLOCKS);
}

/* The park under the night sky: snow to walk on, a bank, the far skyline, sky */
static void park(uint8_t *map, unsigned cols)
{
    for (unsigned col = 0; col < cols; col++) {
        for (unsigned row = 0; row < STAGE_FLOOR_ROWS; row++)
            stage_map_set(map, cols, col, row, (col + row * 2) % 5 == 0 ? SNOW_STEPS : SNOW_GROUND);
        stage_map_set(map, cols, col, 3, SNOW_BANK);
        stage_map_set(map, cols, col, 4, col % 3 == 0 ? SNOW_SKYLINE_B : SNOW_SKYLINE_A);
        for (unsigned row = 5; row < STAGE_MAP_ROWS; row++)
            stage_map_set(map, cols, col, row, SNOW_SKY);
    }
}

void snow_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2])
{
    const unsigned cols = STAGE_CORRIDOR_COLS;

    park(map, cols);
    for (unsigned col = 3; col < STAGE_CORRIDOR_WALL_COL - 4; col += 15)    /* (3, 18, 33, 48) */
        stage_map_put(map, cols, col, 6, SNOW_TREE, 2, 4);
    for (unsigned col = 11; col < STAGE_CORRIDOR_WALL_COL; col += 14)       /* (11, 25, 39, 53) */
        stage_map_put(map, cols, col, 6, SNOW_LAMP, 1, 4);
    stage_map_put(map, cols, 14, 3, SNOW_BENCH, 2, 1);
    stage_map_put(map, cols, 28, 3, SNOW_BENCH, 2, 1);
    stage_map_put(map, cols, 44, 3, SNOW_BENCH, 2, 1);
    stage_map_right_wall(map, cols, STAGE_CORRIDOR_WALL_COL, &ends);
    stage_map_put(map, cols, STAGE_CORRIDOR_WALL_COL, 5, SNOW_GATE, 2, 3);
}

void snow_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2])
{
    const unsigned cols = STAGE_ROOM_COLS;

    park(map, cols);
    stage_map_put(map, cols, 5, 4, SNOW_FOUNTAIN, 3, 2);
    stage_map_put(map, cols, 9, 6, SNOW_TREE, 2, 4);
    stage_map_left_wall(map, cols, STAGE_ROOM_LEFT_COL, &ends);
    stage_map_right_wall(map, cols, STAGE_ROOM_WALL_COL, &ends);
}
