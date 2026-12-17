#include "snow_park_map.h"

static const stage_map_ends ends = { SNOW_SIDE, SNOW_EDGE_LOW, SNOW_EDGE_HIGH, SNOW_RIGHT_A, SNOW_RIGHT_B, SNOW_LEFT };

void snow_map_build_blocks(uint8_t blocks[SNOW_BLOCKS * STAGE_BLOCK_BYTES])
{
    stage_map_blocks(blocks, SNOW_BLOCKS);
}

/* The park, from the floor up: snow, the iron rail, the hedge, the icicled ledge, the night */
static void park(uint8_t *map, unsigned cols)
{
    for (unsigned col = 0; col < cols; col++) {
        for (unsigned row = 0; row < STAGE_FLOOR_ROWS; row++)
            stage_map_set(map, cols, col, row, (col * 3 + row * 2) % 7 == 0 ? SNOW_DIP : SNOW_GROUND);
        stage_map_set(map, cols, col, 3, SNOW_RAIL);
        stage_map_set(map, cols, col, 4, SNOW_HEDGE);
        stage_map_set(map, cols, col, 5, col % 3 == 0 ? SNOW_LEDGE_B : SNOW_LEDGE_A);
        for (unsigned row = 6; row < STAGE_MAP_ROWS; row++)
            stage_map_set(map, cols, col, row, SNOW_SKY);
    }
}

void snow_map_build_corridor(uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2])
{
    static const uint8_t beds[] = { 1, 5, 17, 21, 34, 38, 44, 48 };
    const unsigned cols = STAGE_CORRIDOR_COLS;

    park(map, cols);
    for (unsigned n = 0; n < sizeof beds; n++)
        stage_map_put(map, cols, beds[n], 3, SNOW_BED, 3, 1);
    stage_map_put(map, cols, 12, 4, SNOW_SIGN, 2, 2);
    stage_map_put(map, cols, 29, 4, SNOW_SIGN, 2, 2);
    stage_map_put(map, cols, SNOW_DRILL_COL - 2, 3, SNOW_DOME, 1, 1);
    stage_map_put(map, cols, SNOW_DRILL_COL, 5, SNOW_DRILL, 2, 3);
    stage_map_put(map, cols, SNOW_DRILL_COL, 2, SNOW_DRILL_FOOT, 2, 1);
    stage_map_right_wall(map, cols, STAGE_CORRIDOR_WALL_COL, &ends);
}

void snow_map_build_room(uint8_t map[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2])
{
    const unsigned cols = STAGE_ROOM_COLS;

    park(map, cols);
    stage_map_put(map, cols, 5, 3, SNOW_BED, 3, 1);
    stage_map_put(map, cols, 9, 4, SNOW_SIGN, 2, 2);
    stage_map_left_wall(map, cols, STAGE_ROOM_LEFT_COL, &ends);
    stage_map_right_wall(map, cols, STAGE_ROOM_WALL_COL, &ends);
}
