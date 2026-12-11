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

#include "custom_stage.h"
#include "game/data.h"
#include "tmnt/machine.h"

#include "tora_art.h"
#include "snow_art.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CELL_BYTES          128u
#define TILE_BYTES          32u
#define TORA_FIRST_CODE     0x3240u    /* pose p: cells TORA_FIRST_CODE + p * 16 (the sprite size 4x4's code) */
#define TORA_POSES          8u
#define TORA_CELLS          (TORA_POSES * 16u)
#define BACKGROUND_FIRST    0x4000u    /* kind k (sky 0, ground 1): tiles BACKGROUND_FIRST + k * 16 + ty * 4 + tx */
#define BACKGROUND_KINDS    2u
#define BACKGROUND_TILES    (BACKGROUND_KINDS * 16u)
#define TORA_PALETTE_FIRST  384u       /* sprite bank 8 */
#define SNOW_PALETTE_FIRST  752u       /* layer B colour 7 */
#define PALETTE_COLOURS     16u

static uint8_t saved_cells[TORA_CELLS * CELL_BYTES];
static uint8_t saved_tiles[BACKGROUND_TILES * TILE_BYTES];
static bool loaded;

/* The atlas's frames, one pose each, in tora_pose_id's order (custom/bosses/tora_sprite.h) */
static const uint16_t *const tora_poses[TORA_POSES] = {
	tora_art__frame_tora_idle, tora_art__frame_tora_walk_a, tora_art__frame_tora_walk_b, tora_art__frame_tora_leap,
	tora_art__frame_tora_breath, tora_art__frame_tora_hurt, tora_art__frame_tora_down, tora_art__frame_tora_puff,
};
static const uint16_t *const background_kinds[BACKGROUND_KINDS] = { snow_art__frame_snow_sky, snow_art__frame_snow_ground };

/* A 4x4-cell sprite's cell (cx, cy): its code is the first's plus these */
static const uint8_t cell_x[4] = { 0, 1, 4, 5 };
static const uint8_t cell_y[4] = { 0, 2, 8, 10 };

void custom_art_load(void)
{
	if (!loaded)
	{
		memcpy(saved_cells, &game_sprites[(size_t)TORA_FIRST_CODE * CELL_BYTES], sizeof(saved_cells));
		memcpy(saved_tiles, &game_tiles[(size_t)BACKGROUND_FIRST * TILE_BYTES], sizeof(saved_tiles));
		loaded = true;
	}
	for (unsigned pose = 0; pose < TORA_POSES; pose++)
		for (unsigned cy = 0; cy < 4; cy++)
			for (unsigned cx = 0; cx < 4; cx++)
			{
				const unsigned code = TORA_FIRST_CODE + pose * 16u + cell_x[cx] + cell_y[cy];

				memcpy(&game_sprites[(size_t)code * CELL_BYTES], tora_art_cells[tora_poses[pose][cy * 4u + cx]], CELL_BYTES);
			}
	for (unsigned kind = 0; kind < BACKGROUND_KINDS; kind++)
		for (unsigned ty = 0; ty < 4; ty++)
			for (unsigned tx = 0; tx < 4; tx++)
			{
				const unsigned code = BACKGROUND_FIRST + kind * 16u + ty * 4u + tx;
				const unsigned cell = background_kinds[kind][(ty / 2u) * 2u + tx / 2u];    /* (the picture is 2x2 cells) */
				const unsigned quarter = (ty % 2u) * 2u + tx % 2u;

				memcpy(&game_tiles[(size_t)code * TILE_BYTES], &snow_art_cells[cell][quarter * TILE_BYTES], TILE_BYTES);
			}
}

void custom_art_restore(void)
{
	if (!loaded)
		return;
	memcpy(&game_sprites[(size_t)TORA_FIRST_CODE * CELL_BYTES], saved_cells, sizeof(saved_cells));
	memcpy(&game_tiles[(size_t)BACKGROUND_FIRST * TILE_BYTES], saved_tiles, sizeof(saved_tiles));
	loaded = false;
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

void custom_art_palettes(void)
{
	if (!loaded || custom_stage_current() == NULL)
		return;
	put_palette(TORA_PALETTE_FIRST, tora_art_palette);
	put_palette(SNOW_PALETTE_FIRST, snow_art_palette);
}
