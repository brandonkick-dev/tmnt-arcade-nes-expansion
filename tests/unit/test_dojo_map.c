/* Tests for the Dojo's maps. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "dojo_map.h"

static int failed = 0;

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static uint8_t blocks[DOJO_BLOCKS * STAGE_BLOCK_BYTES];
static uint8_t corridor[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2];
static uint8_t room[STAGE_MAP_ROWS * STAGE_ROOM_COLS * 2];

/* The block a map's cell holds; -1 if its entry is no block's offset */
static int at(const uint8_t *map, unsigned cols, unsigned col, unsigned row)
{
    const unsigned entry = (unsigned)((map[(row * cols + col) * 2] << 8) | map[(row * cols + col) * 2 + 1]);

    return entry % STAGE_BLOCK_BYTES == 0 && entry / STAGE_BLOCK_BYTES < DOJO_BLOCKS
        ? (int)(entry / STAGE_BLOCK_BYTES) : -1;
}

int main(void)
{
    CHECK(DOJO_BLOCKS <= STAGE_BLOCKS_MAX);
    dojo_map_build_blocks(blocks);
    for (unsigned k = 0; k < DOJO_BLOCKS; k++) {
        const uint8_t *block = &blocks[k * STAGE_BLOCK_BYTES];

        /* the attribute's page and the low bytes name the block's 16 tiles from 0x0800 */
        CHECK(block[0] == 0xE4 + k / 16);
        for (unsigned i = 0; i < 16; i++)
            CHECK((unsigned)(0x0800 + (block[0] & 3) * 256 + block[1 + i]) == STAGE_MAP_FIRST_TILE + k * 16 + i);
    }

    dojo_map_build_corridor(corridor);
    dojo_map_build_room(room);
    for (unsigned row = 0; row < STAGE_MAP_ROWS; row++) {
        for (unsigned col = 0; col < STAGE_CORRIDOR_COLS; col++)
            CHECK(at(corridor, STAGE_CORRIDOR_COLS, col, row) >= 0);
        for (unsigned col = 0; col < STAGE_ROOM_COLS; col++)
            CHECK(at(room, STAGE_ROOM_COLS, col, row) >= 0);
    }
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 0) == DOJO_MAT_A);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 3) == DOJO_TRIM);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 0, 6) == DOJO_BEAM);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 3, 6) == DOJO_DOOR);        /* a door's top left, and its bottom right */
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 4, 3) == DOJO_DOOR + 7);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 57, 5) == DOJO_EXIT);       /* the exit, in the side wall */
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 58, 3) == DOJO_EXIT + 5);
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 51, 6) == DOJO_DOOR);       /* furniture past the arcade's own length */
    /* the right wall's floor edge: a column further right each row down */
    for (unsigned row = 0; row < 3; row++) {
        CHECK(at(corridor, STAGE_CORRIDOR_COLS, 57 + 2 - row, row) == DOJO_RIGHT_A);
        CHECK(at(corridor, STAGE_CORRIDOR_COLS, 58 + 2 - row, row) == DOJO_RIGHT_B);
        CHECK(at(room, STAGE_ROOM_COLS, 12 + 2 - row, row) == DOJO_RIGHT_A);
        CHECK(at(room, STAGE_ROOM_COLS, 3 - (2 - row), row) == DOJO_LEFT);
    }
    CHECK(at(corridor, STAGE_CORRIDOR_COLS, 63, 0) == DOJO_SIDE);
    CHECK(at(room, STAGE_ROOM_COLS, 0, 0) == DOJO_SIDE);
    CHECK(at(room, STAGE_ROOM_COLS, 12, 5) == DOJO_ENTRY);     /* Shogun's doorway */

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
