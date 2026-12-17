/*
 * The custom stage's glue to the engine (Bolt 02, SPIKE_02_BOSS.md): the custom stages' waves and scroll lock (the table: custom_stages.c).
 *
 *    The custom modules (custom/) know nothing of the engine; this file, the only one that does, runs them from the
 *    console's overrides (wide.c: start_area_layers, spawn_enemies; wide_turtles.c: turtle_run_all). Each entry point
 *    does nothing unless the custom stage is on, so the game with it off is as it was (HASHCHECK).
 *
 *    A stage borrows one or two areas of the game's (the registry's host_stage, where its waves are, and end_stage, its
 *    end room; neither stage has one since Bolt 04 Task 4.17, and Task 4.19 removes it). Over two, the game's own walk,
 *    scroll and area change stay, and the waves only hold the camera. Its state is a few static variables, outside the
 *    work RAM and so outside tmnt_state_hash(), which is why a LAN game refuses it.
 */
#include "console_internal.h"

#include "custom_art.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#include <stdlib.h>

#define SCENE_PLAY              4u       /* the game's scene of its play */
#define LAST_FOOT_SOLDIER_KIND  0x0Du    /* the spawn lists' kinds up to this are Foot soldiers */
#define SPAWN_LIST_END          0xFFFFu
#define SPAWN_LIST_LIMIT        1024     /* records looked at before the list is taken as having no end */
#define WAVE_MAX                8        /* enemies of one wave alive at once (the waves have 3, 4 and 5) */
#define OBJECT_SLOTS            50u
#define TURTLE_OBJECTS          4u
#define IDLE_OBJECT_SLOT        40u      /* an object of kind 0 the areas start with, nothing of it on the screen */
#define DRILL_BOSS_KIND         0x11u    /* Rocksteady, out of area 1's drill (start_rocksteady) */
#define STAGE_TRIGGER_KIND      0x3Fu    /* the open manhole, used as the park's holes' trigger */
#define DRILL_NO_STEP           5u       /* a drill_arrival_step run_drill_arrival does nothing on */
#define BOSS_MUSIC              0x64u    /* as the game starts it for its own */
#define END_WALL_AHEAD          (128 << 8)
#define END_ROOM_CAMERA         0xA000u  /* layer B's x at the apartment's end (where its drill starts) */

static uint32_t origin;               /* layer B's x as the area starts: the stage's camera 0 */
static uint32_t soldier_record;       /* the spawn list's first Foot soldier's record, the waves' pattern (0: none) */
static uint32_t tracked[WAVE_MAX];    /* the object slots of the wave's enemies that are alive */
static int tracked_count;
static int pending_spawns;            /* the wave's enemies not yet put in (no free object slot) */
static bool boss_in;                  /* our boss has come in (at the corridor's end; in an end room, for the drill's) */
static bool wall_released;            /* the game may write the wall at the corridor's end into its floor map */

/* The custom stage is on and its play is running (custom_boss.c draws Tora only then) */
bool custom_glue_active(void)
{
	return custom_stage_on() != NULL && scene == SCENE_PLAY;
}

/* The stage has a second area, its end room */
static bool two_areas(void)
{
	const custom_stage_def *def = custom_stage_current();

	return def->end_stage != def->host_stage;
}

/* start_area_layers, once the game has set the area's layers: in the stage's first area its state back to its start;
   in either, no enemy of a wave held */
void custom_glue_area_start(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops == NULL)
		return;
	if (stage == custom_stage_current()->host_stage)
		ops->reset();
	origin = LAYER(LAYER_B)->x;
	tracked_count = 0;
	pending_spawns = 0;
	boss_in = false;
	wall_released = false;
	custom_boss_reset();
	custom_art_load();    /* (put back where custom_stage_stop is called) */
	/* no drill: its step is one the game does nothing on, and drill_arrival stays 0, so the area is never beaten */
	if (!ops->drill && stage != custom_stage_current()->host_stage)
		drill_arrival_step = DRILL_NO_STEP;
	if (ops->area_start != NULL)
		ops->area_start();
}

/* The spawn list's enemies are not the stage's: the list's first Foot soldier's record is kept as the waves' pattern and
   its next record moved to its end, so the game's own spawn_enemies puts in none. Before every one of the game's: an
   area's list is set, and first read, before start_area_layers says the area has started (set aside once after that,
   the list's first enemies would still come) */
static void set_spawn_list_aside(void)
{
	uint32_t record = spawn_next, soldier = 0;

	for (int count = 0; count < SPAWN_LIST_LIMIT && SPAWN_RECORD(record)->x != SPAWN_LIST_END; count++)
	{
		if (soldier == 0 && (SPAWN_RECORD(record)->kind_and_parameter >> 8) <= LAST_FOOT_SOLDIER_KIND)
			soldier = record;
		record += 8u;
	}
	spawn_next = record;
	if (soldier != 0)
		soldier_record = soldier;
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

/* One of the arcade's own objects, put at a place on the screen (the board's screen x and y), where it then stays in the
   level: from the game's free objects, or 0 */
uint32_t custom_glue_place_object(uint8_t kind, int screen_x, int screen_y)
{
	uint32_t object = 0, is_free = 0;

	if (soldier_record == 0)
		return 0;
	object_loop_slot = spawn_offset(soldier_record);
	take_free_object(soldier_record, &object, &is_free);
	if (!is_free)
		return 0;
	OBJECT(object)->flags = 1u;
	OBJECT(object)->contacts = 0u;
	OBJECT(object)->kind = kind;
	OBJECT(object)->parameter = 0u;
	OBJECT(object)->routine = 0u;
	OBJECT(object)->state = 0u;
	OBJECT(object)->hit_routine = 0u;
	OBJECT(object)->colour = 0xFFu;
	OBJECT(object)->animation_delay = 0u;
	OBJECT(object)->throw = 0u;
	OBJECT(object)->height_whole = 0u;
	OBJECT(object)->height &= 0xFF00u;
	OBJECT(object)->x = (spawn_x & ~0xFFu) + (uint32_t)((screen_x - 0x1A0) * 256);
	OBJECT(object)->y = (spawn_y & ~0xFFu) + (uint32_t)((screen_y - 0x100) * 256);
	return object;
}

static void start_boss(void)
{
	boss_in = true;
	music = BOSS_MUSIC;
	queue_sound(BOSS_MUSIC);
}

/* The end room of a stage with a boss. With no drill, ours is ready once the screen is at the room's end. With it, the
   game's drill arrives and lets Rocksteady in (update_area_layers), who is taken
   out before he first runs (run_objects, which this is inside), so he counts as no enemy and starts no music; ours takes
   his place. The area is held open from then, the drill said to be still arriving: the game would take it for beaten
   as the drill ends, ours being no enemy of its. The stage ends from the boss's own defeat (custom_boss_leave) */
static void end_room(const custom_stage_ops *ops)
{
	if (ops->boss == NULL)
		return;
	if (!ops->drill)
	{
		if (!boss_in && LAYER(LAYER_B)->x >= END_ROOM_CAMERA)
			start_boss();
		custom_boss_update(boss_in);
		return;
	}
	for (uint32_t slot = TURTLE_OBJECTS; slot < OBJECT_SLOTS; slot++)
	{
		const uint32_t object = OBJECT_ADDRESS(slot);

		if ((OBJECT(object)->flags & 1u) != 0u && OBJECT(object)->kind == DRILL_BOSS_KIND && OBJECT(object)->routine == 0u)
		{
			OBJECT(object)->flags = 0u;
			start_boss();
		}
	}
	if (boss_in && drill_arrival < 0)
	{
		drill_arrival = 1;
		drill_arrival_step = DRILL_NO_STEP;
		custom_map_redraw();    /* (over the landed pod the drill's end draws into our room) */
	}
	custom_boss_update(boss_in);
}

/* For playtests: with TMNT_PLAYTEST=1 in the environment a wave is one enemy, to get to the rest of a stage quickly. Off
   by default; the stages' own counts (custom/stages/) are untouched */
static bool playtest(void)
{
	const char *value = getenv("TMNT_PLAYTEST");

	return value != NULL && value[0] == '1' && value[1] == '\0';
}

/* spawn_enemies, before the game's: the waves. The camera is how far layer B has scrolled; reaching a wave's trigger
   starts it, and the scroll is held (turtle_run_all's limit) until its enemies are all defeated */
void custom_glue_spawn(void)
{
	const custom_stage_ops *ops = custom_stage_on();
	unsigned wave;

	if (ops == NULL)
		return;
	set_spawn_list_aside();
	if (scene != SCENE_PLAY)
		return;
	if (stage != custom_stage_current()->host_stage)
	{
		end_room(ops);    /* (no waves in it) */
		return;
	}
	count_defeated(ops);
	while (pending_spawns > 0 && put_in_enemy())
		pending_spawns--;
	wave = ops->wave_step((int32_t)(LAYER(LAYER_B)->x - origin));
	if (wave != 0u)
	{
		if (playtest())
			while (ops->enemies_alive() > 1u)
				ops->enemy_defeated();
		if (soldier_record == 0)    /* (a list with no Foot soldier: the wave is over as it starts) */
			while (ops->enemies_alive() > 0)
				ops->enemy_defeated();
		else
			pending_spawns = (int)ops->enemies_alive();
	}
	/* one area: the waves all beaten and the camera at the stage's end, the boss comes in (over two, end_room's) */
	if (!two_areas())
	{
		if (!boss_in && ops->waves_done() && ops->enemies_alive() == 0 && pending_spawns == 0
			&& (fx_t)(LAYER(LAYER_B)->x - origin) >= ops->camera_limit())
			start_boss();
		custom_boss_update(boss_in);
	}
}

/* The screen may not scroll past 'limit': the layers all take it, not the segment's own (1328 for the street's) */
static void set_camera_limit(uint32_t limit)
{
	LAYER(WORKING_LAYER)->x_max = limit;
	LAYER(LAYER_A)->x_max = limit;
	LAYER(LAYER_B)->x_max = limit;
}

/* The game writes the corridor's end wall into the floor map once the screen passes its own corridor's (960). Ours is a
   whole number of floor maps longer (512 each, so the wall's columns are the same), and the wall is held back until the
   screen is nearly at our end */
static void hold_end_wall(void)
{
	const custom_stage_def *def = custom_stage_current();

	if (wall_released)
		return;
	wall_released = (fx_t)(LAYER(LAYER_B)->x - origin) >= def->camera_max_x - END_WALL_AHEAD;
	floor_end_walled = wall_released ? 0u : 1u;    /* (not 0: written already, as far as the game knows) */
}

/* turtle_run_all, after the turtles' run: the screen may not go past what the waves allow, and the host's own goings-on
   stay off */
void custom_glue_after_turtles(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops == NULL || scene != SCENE_PLAY)
		return;
	if (!two_areas())
	{
		/* one borrowed area is the whole stage: its later scroll segments never begin, the area is never taken for
		   crossed, and our limit is its end */
		if (scroll_segment != 0u)
		{
			scroll_segment = 0u;
			start_scroll_segment();
			last_segment = 0u;
		}
		set_camera_limit(origin + (uint32_t)ops->camera_limit());
		hold_end_wall();
	}
	else if (stage == custom_stage_current()->host_stage && scroll_segment == 0u)
		set_camera_limit(origin + (uint32_t)ops->camera_limit());    /* (the corridor's own end once the waves are beaten) */
	ops->host_quiet();
}

unsigned custom_glue_strays(void)
{
	unsigned strays = 0;

	for (uint32_t slot = TURTLE_OBJECTS; slot < OBJECT_SLOTS; slot++)
	{
		const uint32_t object = OBJECT_ADDRESS(slot);
		bool waves_own = false;

		for (int index = 0; index < tracked_count; index++)
			waves_own = waves_own || tracked[index] == object;
		if (slot != IDLE_OBJECT_SLOT && !waves_own && (OBJECT(object)->flags & 1u) != 0u
			&& OBJECT(object)->kind != STAGE_TRIGGER_KIND)    /* (the stage's holes) */
			strays++;
	}
	return strays;
}

/* The game's fire along the areas' bottom and top (layer A, from the main loop): none over a custom stage */
void animate_fire_tiles(uint32_t *p_third_row_offset, uint32_t *p_second_row_offset)
{
	if (custom_stage_on() == NULL)
		original_animate_fire_tiles(p_third_row_offset, p_second_row_offset);
}
