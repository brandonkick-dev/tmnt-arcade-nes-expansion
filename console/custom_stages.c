/*
 * The custom stages' table (Bolt 03, SPIKE_03_GLUE.md): one entry of operations a stage, keyed by its custom ID.
 *
 *    custom_glue.c, custom_boss.c, custom_art.c and custom_map.c keep their entry points (the callers in wide.c,
 *    wide_turtles.c, console.c and menu.c are as they were) and call the active stage's operations from here. Stage 101
 *    (SNOWY CENTRAL PARK) has thin adapters over custom/stages/stage_snow_park.c. Each stage owns its state in a static
 *    here.
 */
#include "console_internal.h"

#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "custom_art.h"
#include "stages/stage_map.h"
#include "stages/dojo_map.h"
#include "stages/stage_dojo.h"
#include "stages/stage_snow_park.h"
#include "game.h"

#include <stdio.h>

#include "tora_art.h"
#include "park_art.h"
#include "dojo_art.h"
#include "shogun_art.h"
#include "bosses/shogun_sprite.h"

#define TORA_FIRST_CODE      0x3240u    /* pose p: cells TORA_FIRST_CODE + p * 16 (Bebop's: not in areas 0 and 1) */
#define TORA_POSES           8u
#define TORA_PALETTE_FIRST   384u       /* sprite bank 8 */
#define TILE_PALETTE_FIRST   752u       /* layer B colour 7 (the Dojo's blocks' attribute) */
#define PARK_PALETTE_FIRST   640u       /* layer B colour 0: the park's blocks have all 8 */
#define APRIL_SLOT           47u        /* April's object in areas 0 and 1 (SPIKE_04_HOST) */

/* ---- Stage 101: SNOWY CENTRAL PARK ---- */

static snow_park_state park;

static void park_reset(void)
{
	snow_park_reset(&park);
}

static unsigned park_wave_step(int32_t camera)
{
	return snow_park_step(&park, (fx_t)camera - park.camera_x) != SNOW_PARK_NO_WAVE ? park.enemies_alive : 0u;
}

static void park_enemy_defeated(void)
{
	snow_park_enemy_defeated(&park);
}

static unsigned park_enemies_alive(void)
{
	return park.enemies_alive;
}

static bool park_waves_done(void)
{
	return park.next_wave >= SNOW_PARK_WAVES;
}

static int32_t park_camera_limit(void)
{
	return snow_park_camera_limit(&park);
}

/* The atlases' frames, one pose each, in tora_pose_id's order (custom/bosses/tora_sprite.h) */
static const uint16_t *const tora_poses[TORA_POSES] = {
	tora_art_frame_tora_idle, tora_art_frame_tora_walk_a, tora_art_frame_tora_walk_b, tora_art_frame_tora_leap,
	tora_art_frame_tora_breath, tora_art_frame_tora_hurt, tora_art_frame_tora_down, tora_art_frame_tora_puff,
};

static const custom_art_set park_art = {
	TORA_FIRST_CODE, TORA_POSES, tora_poses, tora_art_cells, tora_art_palette, TORA_PALETTE_FIRST,
	STAGE_MAP_FIRST_TILE, PARK_BLOCKS, NULL, NULL, &park_palettes[0][0], PARK_PALETTE_FIRST, PARK_PALETTES, park_tiles,
};

/* Both stages: the burning building's corridor and apartment (areas 0 and 1), quiet: no April (the object in her slot goes) and
   neither her cry nor the turtles'. Run as each of the two areas starts */
static void quiet_area_start(void)
{
	OBJECT(OBJECT_ADDRESS(APRIL_SLOT))->flags = 0u;
	balloons_said = 1u;
}

/* and each frame of the play: no missiles on turtles who stand still */
static void quiet_host(void)
{
	hurry_time = 0u;
}

/* The glue's own state of a stage, for the test */
static void describe_stage(char *text, size_t size, const char *name, unsigned wave, unsigned alive, int32_t camera)
{
	snprintf(text, size, ", %s wave %u alive %u camera %d scene %u strays %u cried %u idle %u drill %d screen %u music %u bars %u",
		name, wave, alive, (int)(camera >> 8), (unsigned)scene, custom_glue_strays(), (unsigned)balloons_said,
		(unsigned)hurry_time, (int)(int8_t)drill_arrival, (unsigned)(LAYER(LAYER_B)->x >> 8), (unsigned)music,
		(unsigned)OBJECT(OBJECT_ADDRESS(0))->health_bars);
}

static void park_describe(char *text, size_t size)
{
	describe_stage(text, size, "park", (unsigned)park.next_wave, (unsigned)park.enemies_alive, park.camera_x);
}

/* ---- Stage 102: HIGH-TECH DOJO (areas 0 and 1, as stage 101) ---- */

#define SHOGUN_PALETTE_FIRST     (256u + SHOGUN_SPRITE_BANK * 16u)    /* sprite bank 8: entries 384-399 */

static dojo_state dojo;

static void dojo_op_reset(void)
{
	dojo_reset(&dojo);
}

static unsigned dojo_op_wave_step(int32_t camera)
{
	return dojo_step(&dojo, (fx_t)camera - dojo.camera_x) != DOJO_NO_WAVE ? dojo.enemies_alive : 0u;
}

static void dojo_op_enemy_defeated(void)
{
	dojo_enemy_defeated(&dojo);
}

static unsigned dojo_op_enemies_alive(void)
{
	return dojo.enemies_alive;
}

static bool dojo_op_waves_done(void)
{
	return dojo.next_wave >= DOJO_WAVES;
}

static int32_t dojo_op_camera_limit(void)
{
	return dojo_camera_limit(&dojo);
}

/* The pose frames, in shogun_pose_id's order (custom/bosses/shogun_sprite.h) */
static const uint16_t *const shogun_poses[SHOGUN_POSE_COUNT] = {
	shogun_art_frame_shogun_idle, shogun_art_frame_shogun_walk_a, shogun_art_frame_shogun_walk_b,
	shogun_art_frame_shogun_charge, shogun_art_frame_shogun_slash, shogun_art_frame_shogun_hurt,
	shogun_art_frame_shogun_down,
};

static const custom_art_set dojo_art_set = {    /* (Shogun's cells are Shredder's: not in areas 0 and 1) */
	SHOGUN_FIRST_CELL, SHOGUN_POSE_COUNT, shogun_poses, shogun_art_cells, shogun_art_palette, SHOGUN_PALETTE_FIRST,
	STAGE_MAP_FIRST_TILE, DOJO_BLOCKS, dojo_art_frame_dojo_blocks, dojo_art_cells, dojo_art_palette, TILE_PALETTE_FIRST, 1u, NULL,
};

static void dojo_describe(char *text, size_t size)
{
	describe_stage(text, size, "dojo", (unsigned)dojo.next_wave, (unsigned)dojo.enemies_alive, dojo.camera_x);
}

/* The park's map is the generated picture's (tools/make_park_art.py): each block its tiles in order, and one of the 8
   colours in its attribute */
static void park_build_blocks(uint8_t *blocks)
{
	stage_map_blocks(blocks, PARK_BLOCKS);
	for (unsigned k = 0; k < PARK_BLOCKS; k++)
		blocks[k * STAGE_BLOCK_BYTES] = (uint8_t)((blocks[k * STAGE_BLOCK_BYTES] & 0x1Fu) | (unsigned)park_colours[k] << 5);
}

static void park_build_corridor(uint8_t *map)
{
	for (unsigned row = 0; row < STAGE_MAP_ROWS; row++)
		for (unsigned col = 0; col < STAGE_CORRIDOR_COLS; col++)
			stage_map_set(map, STAGE_CORRIDOR_COLS, col, row, park_layout[row * STAGE_CORRIDOR_COLS + col]);
}

static const custom_map_def park_map = {
	PARK_BLOCKS, park_build_blocks, park_build_corridor, NULL,    /* (one corridor: it has no end room) */
};

static const custom_map_def dojo_maps = {
	DOJO_BLOCKS, dojo_map_build_blocks, dojo_map_build_corridor, dojo_map_build_room,
};

static const custom_stage_ops stages[] = {
	{
		CUSTOM_STAGE_SNOW_PARK,
		park_reset, park_wave_step, park_enemy_defeated, park_enemies_alive, park_waves_done, park_camera_limit,
		quiet_host, park_describe,
		&park_art, &park_map, &tora_boss_ops,
		quiet_area_start, true,
	},
	{
		CUSTOM_STAGE_DOJO,
		dojo_op_reset, dojo_op_wave_step, dojo_op_enemy_defeated, dojo_op_enemies_alive, dojo_op_waves_done,
		dojo_op_camera_limit, quiet_host, dojo_describe,
		&dojo_art_set, &dojo_maps, &shogun_boss_ops,
		quiet_area_start, false,    /* (no drill: its boss walks in) */
	},
};

const custom_stage_ops *custom_stage_ops_current(void)
{
	const custom_stage_def *def = custom_stage_current();

	if (def == NULL)
		return NULL;
	for (unsigned index = 0; index < sizeof(stages) / sizeof(stages[0]); index++)
		if (stages[index].custom_id == def->custom_id)
			return &stages[index];
	return NULL;
}

const custom_stage_ops *custom_stage_on(void)
{
	const custom_stage_def *def = custom_stage_current();

	if (def == NULL || game_state != GAME_STATE_GAME || !stage_registry_hosts(def, stage))
		return NULL;
	return custom_stage_ops_current();
}
