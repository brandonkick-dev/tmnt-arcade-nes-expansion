#ifndef TMNT_STAGE_MAP_H
#define TMNT_STAGE_MAP_H

#include <stdint.h>

/* The custom stages' maps over the arcade's areas 0 (the corridor) and 1 (the end room), in the game's own format
 * (SPIKE_04_LOOK.md). A block is 32x32 pixels: an attribute and 16 tile codes' low bytes (no floor: the game writes
 * these areas' floor map itself). A map is 8 blocks high, row 0 the bottom; rows 0-2 are the floor, 3-6 the back wall,
 * 7 off screen (but the screen shakes). Its entries are blocks' offsets, high byte first.
 *
 * Block k of a stage's art is the tiles STAGE_MAP_FIRST_TILE + k * 16 .. + 15, row by row from the top. */

#define STAGE_MAP_ROWS          8
#define STAGE_CORRIDOR_COLS     64
#define STAGE_ROOM_COLS         24
#define STAGE_BLOCK_BYTES       17
#define STAGE_BLOCKS_MAX        64
#define STAGE_BLOCK_ATTR        0xE4       /* colour 7 (palette 752), code page 0x0800; the next pages 0xE5-0xE7 */
#define STAGE_MAP_FIRST_TILE    0x0800
#define STAGE_FLOOR_ROWS        3

/* The columns where a right-hand side wall begins (its 45 degree floor edge follows the game's), and the end room's
 * left side's first floor slant */
#define STAGE_CORRIDOR_WALL_COL 57
#define STAGE_ROOM_WALL_COL     12
#define STAGE_ROOM_LEFT_COL     3

/* A stage's blocks for the side walls: the wall itself; its edge against the back wall, on the bank row and above it;
 * the two pieces of a right wall's floor edge; the left wall's one */
typedef struct {
    uint8_t side, edge_low, edge_high, right_a, right_b, left;
} stage_map_ends;

static inline void stage_map_blocks(uint8_t *blocks, unsigned count)
{
    for (unsigned k = 0; k < count; k++) {
        blocks[k * STAGE_BLOCK_BYTES] = (uint8_t)(STAGE_BLOCK_ATTR + k / 16);
        for (unsigned i = 0; i < 16; i++)
            blocks[k * STAGE_BLOCK_BYTES + 1 + i] = (uint8_t)((k % 16) * 16 + i);
    }
}

/* One block into the map (outside it: nothing) */
static inline void stage_map_set(uint8_t *map, unsigned cols, unsigned col, unsigned row, unsigned block)
{
    if (col < cols && row < STAGE_MAP_ROWS) {
        map[(row * cols + col) * 2] = (uint8_t)((block * STAGE_BLOCK_BYTES) >> 8);
        map[(row * cols + col) * 2 + 1] = (uint8_t)(block * STAGE_BLOCK_BYTES);
    }
}

/* An object of width x height blocks, numbered from 'first' row by row from its top left; its top at row 'top' */
static inline void stage_map_put(uint8_t *map, unsigned cols, unsigned col, unsigned top, unsigned first,
                                 unsigned width, unsigned height)
{
    for (unsigned y = 0; y < height && y <= top; y++)
        for (unsigned x = 0; x < width; x++)
            stage_map_set(map, cols, col + x, top - y, first + y * width + x);
}

/* The right-hand side wall from column 'col' on: its edge a column wide over the back wall, then the wall; on the floor
 * the edge runs a column further right each row down */
static inline void stage_map_right_wall(uint8_t *map, unsigned cols, unsigned col, const stage_map_ends *ends)
{
    for (unsigned row = STAGE_FLOOR_ROWS; row < STAGE_MAP_ROWS; row++) {
        stage_map_set(map, cols, col, row, row == STAGE_FLOOR_ROWS ? ends->edge_low : ends->edge_high);
        for (unsigned x = col + 1; x < cols; x++)
            stage_map_set(map, cols, x, row, ends->side);
    }
    for (unsigned row = 0; row < STAGE_FLOOR_ROWS; row++) {
        const unsigned at = col + (STAGE_FLOOR_ROWS - 1 - row);

        stage_map_set(map, cols, at, row, ends->right_a);
        stage_map_set(map, cols, at + 1, row, ends->right_b);
        for (unsigned x = at + 2; x < cols; x++)
            stage_map_set(map, cols, x, row, ends->side);
    }
}

/* The end room's left side wall: the floor edge starts at column 'col' and runs a column left each row down */
static inline void stage_map_left_wall(uint8_t *map, unsigned cols, unsigned col, const stage_map_ends *ends)
{
    for (unsigned row = STAGE_FLOOR_ROWS; row < STAGE_MAP_ROWS; row++)
        for (unsigned x = 0; x <= col; x++)
            stage_map_set(map, cols, x, row, ends->side);
    for (unsigned row = 0; row < STAGE_FLOOR_ROWS; row++) {
        const unsigned at = col - (STAGE_FLOOR_ROWS - 1 - row);

        stage_map_set(map, cols, at, row, ends->left);
        for (unsigned x = 0; x < at; x++)
            stage_map_set(map, cols, x, row, ends->side);
    }
}

#endif /* TMNT_STAGE_MAP_H */
