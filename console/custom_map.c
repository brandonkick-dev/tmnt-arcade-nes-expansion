/*
 * The custom stages' maps (Bolt 02, SPIKE_02_MAPS.md): their backgrounds in the game's own format.
 *
 *    The map and its blocks are built into static buffers (custom/stages/*_map.c), made readable to the
 *    program as data at addresses nothing on the board uses (assets_set_overlay), and layer B is pointed at them. The
 *    engine's drawing, column streaming, floor map and WIDE code then work as they do on the street's own.
 *
 *    Both stages are over areas 0 and 1, whose floor the game's code writes itself, so our blocks carry none and any
 *    map plays as the arcade's (SPIKE_04_LOOK.md). The area's map is installed as it starts.
 */
#include "console_internal.h"

#include "custom_stage.h"
#include "stages/stage_map.h"
#include "game.h"
#include "game/assets.h"
#include "tmnt/machine.h"

#define BLOCKS_ADDRESS      0xE00000u    /* nothing on the board is here */
#define MAP_ADDRESS         0xE01000u
#define BLOCKS_SLOT         0
#define MAP_SLOT            1
#define ROOM_AREA           1u           /* area 0 is the corridor */

static uint8_t blocks[STAGE_BLOCKS_MAX * STAGE_BLOCK_BYTES];
static uint8_t map[STAGE_MAP_ROWS * STAGE_CORRIDOR_COLS * 2];
static bool installed;

void custom_map_redraw(void)
{
	if (!installed)
		return;
	load_layer_b();    /* (the layer drawn from our map) */
	draw_whole_layer(TILE_RAM + 0x4000u);
	save_layer_b();
}

void custom_map_set(unsigned col, unsigned row, unsigned block)
{
	if (!installed || area == ROOM_AREA)
		return;
	stage_map_set(map, STAGE_CORRIDOR_COLS, col, row, block);
	assets_set_overlay(MAP_SLOT, MAP_ADDRESS, map, sizeof(map));    /* (it keeps a copy of its own) */
	custom_layer_b_columns((int)col * 32, 32);    /* (on screen: in the ring) */
}

void custom_map_install(void)
{
	const custom_stage_ops *ops = custom_stage_on();
	const custom_map_def *def = ops != NULL ? ops->map : NULL;

	if (def == NULL || def->blocks > STAGE_BLOCKS_MAX || area > ROOM_AREA || (area == ROOM_AREA && def->build_room == NULL))
	{
		if (installed)    /* (a game after the stage's: the overlays go) */
		{
			assets_set_overlay(BLOCKS_SLOT, 0u, NULL, 0u);
			assets_set_overlay(MAP_SLOT, 0u, NULL, 0u);
			installed = false;
		}
		return;
	}
	const unsigned cols = area == ROOM_AREA ? STAGE_ROOM_COLS : STAGE_CORRIDOR_COLS;

	def->build_blocks(blocks);
	(area == ROOM_AREA ? def->build_room : def->build_corridor)(map);
	assets_set_overlay(BLOCKS_SLOT, BLOCKS_ADDRESS, blocks, def->blocks * STAGE_BLOCK_BYTES);
	assets_set_overlay(MAP_SLOT, MAP_ADDRESS, map, STAGE_MAP_ROWS * cols * 2u);
	installed = true;
	LAYER(LAYER_B)->map = MAP_ADDRESS;
	LAYER(LAYER_B)->blocks = BLOCKS_ADDRESS;
	LAYER(LAYER_B)->map_width = cols * 2u;
	custom_map_redraw();
}
