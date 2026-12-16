/*
 * The custom stage's art (Bolt 02, SPIKE_02_ART.md): see custom_art.h.
 *
 *    The generated headers hold 16x16 cells in the K051960's own format (an 8x8 quarter is 8 rows of 4 bytes, byte p
 *    the bit plane p, the leftmost pixel bit 7; a cell is its four quarters: top left, top right, bottom left, bottom
 *    right), so a sprite cell is copied as it is and a background tile is one quarter of a cell.
 *
 *    Static save buffers, no heap. Nothing here includes game.h: the art is outside the work RAM.
 */
#include "custom_art.h"

#include "console_internal.h"
#include "custom_stage.h"
#include "game/data.h"
#include "tmnt/machine.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CELL_BYTES          128u
#define TILE_BYTES          32u
#define PALETTE_COLOURS     16u
/* One save buffer pair, for the largest set (only one stage is on): 8 poses of 16 cells and 3 kinds of 16 tiles */
#define SAVED_CELLS         (8u * 16u)
#define SAVED_TILES         (3u * 16u)    /* (none of either stage's until Task 4.12) */

static uint8_t saved_cells[SAVED_CELLS * CELL_BYTES];
static uint8_t saved_tiles[SAVED_TILES * TILE_BYTES];
static const custom_art_set *loaded;    /* the set whose art is in (and whose originals are saved), or NULL */

/* A 4x4-cell sprite's cell (cx, cy): its code is the first's plus these */
static const uint8_t cell_x[4] = { 0, 1, 4, 5 };
static const uint8_t cell_y[4] = { 0, 2, 8, 10 };

void custom_art_load(void)
{
	const custom_stage_ops *ops = custom_stage_on();
	const custom_art_set *set = ops != NULL ? ops->art : NULL;

	if (set == NULL || set->poses * 16u > SAVED_CELLS || set->tile_kinds * 16u > SAVED_TILES)
		return;
	if (loaded == NULL)
	{
		memcpy(saved_cells, &game_sprites[(size_t)set->first_sprite_code * CELL_BYTES], set->poses * 16u * CELL_BYTES);
		memcpy(saved_tiles, &game_tiles[(size_t)set->first_tile_code * TILE_BYTES], set->tile_kinds * 16u * TILE_BYTES);
		loaded = set;
	}
	for (unsigned pose = 0; pose < set->poses; pose++)
		for (unsigned cy = 0; cy < 4; cy++)
			for (unsigned cx = 0; cx < 4; cx++)
			{
				const unsigned code = set->first_sprite_code + pose * 16u + cell_x[cx] + cell_y[cy];

				memcpy(&game_sprites[(size_t)code * CELL_BYTES], set->sprite_cells[set->pose_frames[pose][cy * 4u + cx]], CELL_BYTES);
			}
	for (unsigned kind = 0; kind < set->tile_kinds; kind++)
		for (unsigned ty = 0; ty < 4; ty++)
			for (unsigned tx = 0; tx < 4; tx++)
			{
				const unsigned code = set->first_tile_code + kind * 16u + ty * 4u + tx;
				const unsigned cell = set->tile_frames[kind][(ty / 2u) * 2u + tx / 2u];    /* (the picture is 2x2 cells) */
				const unsigned quarter = (ty % 2u) * 2u + tx % 2u;

				memcpy(&game_tiles[(size_t)code * TILE_BYTES], &set->tile_cells[cell][quarter * TILE_BYTES], TILE_BYTES);
			}
}

void custom_art_restore(void)
{
	if (loaded == NULL)
		return;
	memcpy(&game_sprites[(size_t)loaded->first_sprite_code * CELL_BYTES], saved_cells, loaded->poses * 16u * CELL_BYTES);
	memcpy(&game_tiles[(size_t)loaded->first_tile_code * TILE_BYTES], saved_tiles, loaded->tile_kinds * 16u * TILE_BYTES);
	loaded = NULL;
}

/* A palette entry as the board keeps it: the high byte first (the packer's BGR555 values are already its format) */
static void put_palette(unsigned first, const uint16_t *colours)
{
	for (unsigned index = 0; index < PALETTE_COLOURS; index++)
	{
		tmnt_board.palette[(first + index) * 2u] = (uint8_t)(colours[index] >> 8);
		tmnt_board.palette[(first + index) * 2u + 1u] = (uint8_t)colours[index];
	}
}

/* One colour of the board's palette (the packer's BGR555, as put_palette writes it) */
void custom_art_set_colour(unsigned entry, uint16_t colour)
{
	tmnt_board.palette[entry * 2u] = (uint8_t)(colour >> 8);
	tmnt_board.palette[entry * 2u + 1u] = (uint8_t)colour;
}

void custom_art_palettes(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (loaded == NULL || custom_stage_current() == NULL)
		return;
	if (loaded->sprite_palette != NULL)
		put_palette(loaded->sprite_palette_first, loaded->sprite_palette);
	if (loaded->tile_palette != NULL)
		put_palette(loaded->tile_palette_first, loaded->tile_palette);
	if (ops != NULL && ops->palettes != NULL)
		ops->palettes();    /* (a stage's own colours over them; neither stage has any now) */
}
