/*
 * The custom stage's glue to the engine (Bolt 02, SPIKE_02_BOSS.md): the custom stages' waves and scroll lock (the table: custom_stages.c).
 *
 *    The custom modules (custom/) know nothing of the engine; this file, the only one that does, runs them from the
 *    console's overrides (wide.c: start_area_layers, spawn_enemies; wide_turtles.c: turtle_run_all). Each entry point
 *    does nothing unless the custom stage is on, so the game with it off is as it was (HASHCHECK).
 *
 *    A stage borrows a host area of the game's (the registry's host_stage). Its own state is a few static variables, outside the work RAM and so
 *    outside tmnt_state_hash(), which is why a LAN game refuses it.
 */
#include "console_internal.h"

#include "custom_art.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#define SCENE_PLAY              4u       /* the game's scene of its play */
#define LAST_FOOT_SOLDIER_KIND  0x0Du    /* the spawn lists' kinds up to this are Foot soldiers */
#define SPAWN_LIST_END          0xFFFFu
#define SPAWN_LIST_LIMIT        1024     /* records looked at before the list is taken as having no end */
#define WAVE_MAX                8        /* enemies of one wave alive at once (the waves have 3, 4 and 5) */

static uint32_t origin;               /* layer B's x as the area starts: the stage's camera 0 */
static bool list_skip_pending;        /* the area has started and its spawn list is not yet set aside */
static uint32_t soldier_record;       /* the spawn list's first Foot soldier's record, the waves' pattern (0: none) */
static uint32_t tracked[WAVE_MAX];    /* the object slots of the wave's enemies that are alive */
static int tracked_count;
static int pending_spawns;            /* the wave's enemies not yet put in (no free object slot) */

/* The custom stage is on and its play is running (custom_boss.c draws Tora only then) */
bool custom_glue_active(void)
{
	return custom_stage_on() != NULL && scene == SCENE_PLAY;
}

/* start_area_layers, once the game has set the area's layers: the stage's state back to its start */
void custom_glue_area_start(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops == NULL)
		return;
	ops->reset();
	origin = LAYER(LAYER_B)->x;
	list_skip_pending = true;    /* (spawn_next is set later, by start_area_spawns) */
	soldier_record = 0;
	tracked_count = 0;
	pending_spawns = 0;
	custom_boss_reset();
	custom_art_load();    /* (put back where custom_stage_stop is called) */
}

/* The spawn list's enemies are not the stage's: the first Foot soldier's record is kept as the waves' pattern and the
   list's next record moved to its end, so the game's own spawn_enemies puts in none */
static void set_spawn_list_aside(void)
{
	uint32_t record = spawn_next;

	for (int count = 0; count < SPAWN_LIST_LIMIT && SPAWN_RECORD(record)->x != SPAWN_LIST_END; count++)
	{
		if (soldier_record == 0 && (SPAWN_RECORD(record)->kind_and_parameter >> 8) <= LAST_FOOT_SOLDIER_KIND)
			soldier_record = record;
		record += 8u;
	}
	spawn_next = record;
	list_skip_pending = false;
}

/* One of the wave's enemies, put in as the game puts in a spawn list's (objects/spawns.c): from the right of the
   screen, from the pattern's record. False when no object slot is free (the next frame tries again) */
static bool put_in_enemy(void)
{
	uint32_t object = 0, is_free = 0;
	const uint32_t offset = spawn_offset(soldier_record);

	object_loop_slot = offset;
	take_free_object(soldier_record, &object, &is_free);
	if (!is_free || tracked_count >= WAVE_MAX)
		return false;
	OBJECT(object)->flags = 1u;
	OBJECT(object)->contacts = 0u;
	OBJECT(object)->kind = (uint8_t)(SPAWN_RECORD(soldier_record)->kind_and_parameter >> 8u);
	OBJECT(object)->parameter = (uint8_t)SPAWN_RECORD(soldier_record)->kind_and_parameter;
	OBJECT(object)->routine = 0u;
	OBJECT(object)->state = 0u;
	OBJECT(object)->hit_routine = 0u;
	OBJECT(object)->colour = 0xFFu;
	OBJECT(object)->animation_delay = 0u;
	OBJECT(object)->throw = 0u;
	OBJECT(object)->height_whole = SPAWN_RECORD(soldier_record)->height;
	OBJECT(object)->height &= 0xFF00u;
	OBJECT(object)->x = ((spawn_x >> 8) + SCREEN_MARGIN(offset)->x) << 8;
	OBJECT(object)->y = (uint32_t)SPAWN_RECORD(soldier_record)->y << 8;
	tracked[tracked_count++] = object;
	return true;
}

/* A wave's enemy is defeated when its slot is free again (or taken by an object of another kind) */
static void count_defeated(const custom_stage_ops *ops)
{
	for (int index = 0; index < tracked_count; )
	{
		const uint32_t object = tracked[index];

		if (OBJECT(object)->flags == 0u
			|| OBJECT(object)->kind != (uint8_t)(SPAWN_RECORD(soldier_record)->kind_and_parameter >> 8u))
		{
			ops->enemy_defeated();
			tracked[index] = tracked[--tracked_count];
		}
		else
			index++;
	}
}

/* spawn_enemies, before the game's: the waves. The camera is how far layer B has scrolled; reaching a wave's trigger
   starts it, and the scroll is held (turtle_run_all's limit) until its enemies are all defeated */
void custom_glue_spawn(void)
{
	const custom_stage_ops *ops = custom_stage_on();
	unsigned wave;

	if (ops == NULL)
		return;
	if (list_skip_pending)
		set_spawn_list_aside();
	if (scene != SCENE_PLAY)
		return;
	count_defeated(ops);
	if (ops->frame != NULL)
		ops->frame((int32_t)(LAYER(LAYER_B)->x - origin));
	while (pending_spawns > 0 && put_in_enemy())
		pending_spawns--;
	wave = ops->wave_step((int32_t)(LAYER(LAYER_B)->x - origin));
	if (wave != 0u)
	{
		if (soldier_record == 0)    /* (a list with no Foot soldier: the wave is over as it starts) */
			while (ops->enemies_alive() > 0)
				ops->enemy_defeated();
		else
			pending_spawns = (int)ops->enemies_alive();
	}
	/* (the waves all beaten and the camera at the stage's end: the boss) */
	custom_boss_update(ops->waves_done() && ops->enemies_alive() == 0 && pending_spawns == 0
		&& (fx_t)(LAYER(LAYER_B)->x - origin) >= ops->camera_limit());
}

/* turtle_run_all, after the turtles' run: the street's later scroll segments never begin (segment 0 again), the
   screen may not go past what the waves allow, and the street's TV and Bebop's lines stay off */
/* Ice (SNOW_ICE_DECEL): a turtle that walked keeps its speed, and once the stick is released it slides on, slowing,
   until it stops or meets a wall. Only on the ground standing or walking (routine 0 or 1, state 0): the attack, hit and jump
   routines clear the slide. A slide never carries the turtle out of the screen: turtle_run_all clamps x after
   turtle_move. */
#define TURTLE_SLOTS       4u
#define WALL_CONTACTS      0x28u    /* the sides' contacts (as turtle_move reads them) */

static fx_t slide[TURTLE_SLOTS];

void custom_glue_ice(uint32_t object, int32_t walked_dx)
{
	const uint32_t slot = (object - OBJECT_ADDRESS(0)) / 0x50u;
	const custom_stage_ops *ops = custom_stage_on();

	if (slot >= TURTLE_SLOTS)
		return;
	if (ops == NULL || ops->slide == NULL || scene != SCENE_PLAY || OBJECT(object)->routine > 1u || OBJECT(object)->state != 0u
		|| OBJECT(object)->height_whole != OBJECT(object)->floor_height)
	{
		slide[slot] = 0;
		return;
	}
	{
		const fx_t extra = ops->slide(&slide[slot], (fx_t)walked_dx);

		if (extra != 0 && (OBJECT(object)->contacts & WALL_CONTACTS) != 0u)
			slide[slot] = 0;    /* (a wall stops it) */
		else
			OBJECT(object)->x += (uint32_t)(int32_t)extra;
	}
}

void custom_glue_after_turtles(void)
{
	const custom_stage_ops *ops = custom_stage_on();
	uint32_t limit = 0;

	if (ops == NULL || scene != SCENE_PLAY)
		return;
	if (scroll_segment != 0u)
	{
		scroll_segment = 0u;
		start_scroll_segment();
	}
	limit = origin + (uint32_t)ops->camera_limit();
	LAYER(WORKING_LAYER)->x_max = limit;
	LAYER(LAYER_A)->x_max = limit;    /* (the layers all take the stage's limit, not the segment's own: 1328 for the street's) */
	LAYER(LAYER_B)->x_max = limit;
	ops->host_quiet();
}
