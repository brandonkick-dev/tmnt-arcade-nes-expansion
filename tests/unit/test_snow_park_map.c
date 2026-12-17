/* Tests for the Snow Park maps. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "snow_park_map.h"

static int failed = 0;

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static uint8_t blocks[SNOW_BLOCKS * STAGE_BLOCK_BYTES];
static uint8_t corridor[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2];
static uint8_t room[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2];

/* The block a map's cell holds; -1 if its entry is no block's offset */
static int at(const uint8_t *map, unsigned cols, unsigned col, unsigned row)
{
    const unsigned entry = (unsigned)((map[(row * cols + col) * 2] << 8) | map[(row * cols + col) * 2 + 1]);

    return entry % STAGE_BLOCK_BYTES == 0 && entry / STAGE_BLOCK_BYTES < SNOW_BLOCKS
        ? (int)(entry / STAGE_BLOCK_BYTES) : -1;
}

int main(void)
{
    CHECK(SNOW_BLOCKS <= STAGE_BLOCKS_MAX);
    snow_map_build_blocks(blocks);
    for (unsigned k = 0; k < SNOW_BLOCKS; k++) {
        const uint8_t *block = &blocks[k * STAGE_BLOCK_BYTES];

        /* the attribute's page and the low bytes name the block's 16 tiles from 0x0800 */
        CHECK(block[0] == 0xE4 + k / 16);
        for (unsigned i = 0; i < 16; i++)
            CHECK((unsigned)(0x0800 + (block[0] & 3) * 256 + block[1 + i]) == STAGE_MAP_FIRST_TILE + k * 16 + i);
    }

    snow_map_build_corridor(corridor);
    snow_map_build_room(room);
    for (unsigned row = 0; row < STAGE_MAP_ROWS; row++) {
        for (unsigned col = 0; col < STAGE_CORRIDOR_COLS; col++)
            CHECK(at(corridor, STAGE_CORRIDOR_COLS, col, row) >= 0);
        for (unsigned col = 0; col < STAGE_ROOM_COLS; col++)
            CHECK(at(room, STAGE_ROOM_COLS, col, row) >= 0);
    }
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 0) == SNOW_DIP);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 3) == SNOW_RAIL);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 4) == SNOW_HEDGE);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 7) == SNOW_SKY);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 12, 4) == SNOW_SIGN);       /* the sign's top left, and its bottom right */
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 13, 3) == SNOW_SIGN + 3);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, SNOW_DRILL_COL, 5) == SNOW_DRILL);      /* the drill near the end */
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, SNOW_DRILL_COL + 1, 3) == SNOW_DRILL + 5);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, SNOW_DRILL_COL, 2) == SNOW_DRILL_FOOT);
    /* the right wall's floor edge: a column further right each row down */
    for (unsigned row = 0; row < 3; row++) {
        CHECK(at(corridor, STAGE_CORRIDOR_COLS, 57 + 2 - row, row) == SNOW_RIGHT_A);
        CHECK(at(corridor, STAGE_CORRIDOR_COLS, 58 + 2 - row, row) == SNOW_RIGHT_B);
        CHECK(at(room, STAGE_ROOM_COLS, 12 + 2 - row, row) == SNOW_RIGHT_A);
        CHECK(at(room, STAGE_ROOM_COLS, 3 - (2 - row), row) == SNOW_LEFT);
    }
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 63, 0) == SNOW_SIDE);
    CHECK(at(room, STAGE_ROOM_COLS, 0, 0) == SNOW_SIDE);
    CHECK(at(room, STAGE_ROOM_COLS, 5, 3) == SNOW_BED);

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
