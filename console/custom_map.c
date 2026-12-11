/*
 * The custom stage's map (Bolt 02, SPIKE_02_MAPS.md): SNOWY CENTRAL PARK's background in the game's own format.
 *
 *    The map and its blocks are built into static buffers (custom/stages/snow_park_map.c), made readable to the
 *    program as data at addresses nothing on the board uses (assets_set_overlay), and layer B is pointed at them. The
 *    engine's drawing, column streaming, floor map and WIDE code then work as they do on the street's own.
 *
 *    The floor is the street's: the floor cells of the host's block in the starting column, for each row, repeated
 *    across the stage (their values are not documented, so none are invented).
 */
#include "console_internal.h"

#include "custom_stage.h"
#include "stages/snow_park_map.h"
#include "game.h"
#include "game/assets.h"
#include "tmnt/machine.h"
#include <string.h>

#define BLOCKS_ADDRESS      0xE00000u    /* nothing on the board is here */
#define MAP_ADDRESS         0xE01000u
#define BLOCKS_SLOT         0
#define MAP_SLOT            1
#define COLUMN_SHIFT        13           /* a 24.8 x's map column: 32 pixels */
#define FLOOR_CELLS         16

static uint8_t blocks[SNOW_MAP_ROWS * SNOW_BLOCK_BYTES];
static uint8_t map[SNOW_MAP_ROWS * SNOW_MAP_WIDTH];
static uint8_t floor_cells[SNOW_MAP_ROWS][FLOOR_CELLS];
static bool installed;

static bool snow_park_on(void)
{
	const custom_stage_def *def = custom_stage_current();

	return def != NULL && def->custom_id == CUSTOM_STAGE_SNOW_PARK && game_state == GAME_STATE_GAME
		&& stage == def->host_stage;
}

/* Each row's floor cells: the host's block in the starting column, as layer B's map and blocks hold it. The host's
   map is the blocks' predecessor, so its rows are the gap between them over its width (the street's is 24: past its
   last, the map's data is the blocks', and a block read from it would be anywhere); rows we have more of take the
   last row's */
static void build_floor(void)
{
	const uint32_t host_map = LAYER(LAYER_B)->map, host_blocks = LAYER(LAYER_B)->blocks;
	const uint32_t width = LAYER(LAYER_B)->map_width;
	const uint32_t column = (uint32_t)(LAYER(LAYER_B)->x >> COLUMN_SHIFT);
	uint32_t rows = width != 0u && host_blocks > host_map ? (host_blocks - host_map) / width : 1u;

	if (rows < 1u)
		rows = 1u;
	if (rows > SNOW_MAP_ROWS)
		rows = SNOW_MAP_ROWS;
	for (uint32_t row = 0; row < SNOW_MAP_ROWS; row++)
	{
		const uint32_t host_row = row < rows ? row : rows - 1u;
		const uint32_t block = host_blocks + MAP_ENTRY(host_map + host_row * width + column * 2u);

		for (uint32_t cell = 0; cell < FLOOR_CELLS; cell++)
			floor_cells[row][cell] = BLOCK_BYTE(block + 1u + cell);
	}
}

void custom_map_install(void)
{
	if (!snow_park_on())
	{
		if (installed)    /* (a game after the stage's: the overlays go) */
		{
			assets_set_overlay(BLOCKS_SLOT, 0u, NULL, 0u);
			assets_set_overlay(MAP_SLOT, 0u, NULL, 0u);
			installed = false;
		}
		return;
	}
	build_floor();
	snow_map_build_blocks(blocks, (const uint8_t (*)[FLOOR_CELLS])floor_cells);
	snow_map_build_map(map);
	assets_set_overlay(BLOCKS_SLOT, BLOCKS_ADDRESS, blocks, sizeof(blocks));
	assets_set_overlay(MAP_SLOT, MAP_ADDRESS, map, sizeof(map));
	installed = true;
	LAYER(LAYER_B)->map = MAP_ADDRESS;
	LAYER(LAYER_B)->blocks = BLOCKS_ADDRESS;
	LAYER(LAYER_B)->map_width = SNOW_MAP_WIDTH;
	load_layer_b();    /* (the layer drawn again, from our map: its tiles, and the floor map's cells with them) */
	draw_whole_layer_and_floor(TILE_RAM + 0x4000u);
	save_layer_b();
}
