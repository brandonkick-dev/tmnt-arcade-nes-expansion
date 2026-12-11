/*
 * The custom stages' table (Bolt 03, SPIKE_03_GLUE.md): one entry of operations a stage, keyed by its custom ID.
 *
 *    custom_glue.c, custom_boss.c, custom_art.c and custom_map.c keep their entry points (the callers in wide.c,
 *    wide_turtles.c, console.c and menu.c are as they were) and call the active stage's operations from here. Stage 101
 *    (SNOWY CENTRAL PARK) is the one entry for now: thin adapters over custom/stages/stage_snow_park.c and Tora's code
 *    in custom_boss.c, so its behaviour is exactly what it was. Each stage owns its state in a static here.
 */
#include "console_internal.h"

#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "stages/snow_park_map.h"
#include "stages/stage_dojo.h"
#include "stages/stage_snow_park.h"
#include "game.h"

#include <stdio.h>

#include "tora_art.h"
#include "snow_art.h"

#define TORA_FIRST_CODE      0x3240u    /* pose p: cells TORA_FIRST_CODE + p * 16 */
#define TORA_POSES           8u
#define BACKGROUND_FIRST     0x4000u    /* kind k (sky 0, ground 1): tiles BACKGROUND_FIRST + k * 16 + ty * 4 + tx */
#define BACKGROUND_KINDS     2u
#define TORA_PALETTE_FIRST   384u       /* sprite bank 8 */
#define SNOW_PALETTE_FIRST   752u       /* layer B colour 7 */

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

/* The street's TV and Bebop's lines stay off */
static void park_host_quiet(void)
{
	tv_time = 0xFFFFu;
	bebop_exchange_lines = 0u;
}

/* The atlases' frames, one pose each, in tora_pose_id's order (custom/bosses/tora_sprite.h) */
static const uint16_t *const tora_poses[TORA_POSES] = {
	tora_art_frame_tora_idle, tora_art_frame_tora_walk_a, tora_art_frame_tora_walk_b, tora_art_frame_tora_leap,
	tora_art_frame_tora_breath, tora_art_frame_tora_hurt, tora_art_frame_tora_down, tora_art_frame_tora_puff,
};
static const uint16_t *const background_kinds[BACKGROUND_KINDS] = { snow_art_frame_snow_sky, snow_art_frame_snow_ground };

static const custom_art_set park_art = {
	TORA_FIRST_CODE, TORA_POSES, tora_poses, tora_art_cells, tora_art_palette, TORA_PALETTE_FIRST,
	BACKGROUND_FIRST, BACKGROUND_KINDS, background_kinds, snow_art_cells, snow_art_palette, SNOW_PALETTE_FIRST,
};

static void park_build_blocks(uint8_t *blocks, const uint8_t (*floor_cells)[16])
{
	snow_map_build_blocks(blocks, floor_cells);
}

static void park_build_map(uint8_t *map)
{
	snow_map_build_map(map);
}

static const custom_map_def park_map = {
	SNOW_MAP_ROWS, SNOW_MAP_WIDTH, SNOW_MAP_ROWS * SNOW_BLOCK_BYTES, SNOW_MAP_ROWS * SNOW_MAP_WIDTH, true,
	park_build_blocks, park_build_map,
};

/* ---- Stage 102: HIGH-TECH DOJO (the Technodrome's area 8) ---- */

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

/* The Technodrome's lift stays off (the camera is held under its trigger too): no layer step runs */
static void dojo_host_quiet(void)
{
	layers_step = 0u;
}

static void dojo_describe(char *text, size_t size)
{
	snprintf(text, size, ", dojo wave %u alive %u camera %d", (unsigned)dojo.next_wave, (unsigned)dojo.enemies_alive,
		(int)(dojo.camera_x >> 8));
}

static const custom_stage_ops stages[] = {
	{
		CUSTOM_STAGE_SNOW_PARK,
		park_reset, park_wave_step, park_enemy_defeated, park_enemies_alive, park_waves_done, park_camera_limit,
		snow_park_slide, park_host_quiet, NULL,
		&park_art, &park_map, &tora_boss_ops,
	},
	{
		CUSTOM_STAGE_DOJO,
		dojo_op_reset, dojo_op_wave_step, dojo_op_enemy_defeated, dojo_op_enemies_alive, dojo_op_waves_done,
		dojo_op_camera_limit, NULL, dojo_host_quiet, dojo_describe,
		NULL, NULL, NULL,    /* (art, map and boss: Tasks 3.12-3.14) */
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

	if (def == NULL || game_state != GAME_STATE_GAME || stage != def->host_stage)
		return NULL;
	return custom_stage_ops_current();
}
