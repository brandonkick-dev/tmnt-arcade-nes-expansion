/*
 * The custom stage's glue to the engine (Bolt 02, SPIKE_02_BOSS.md): the custom stages' waves and scroll lock (the table: custom_stages.c).
 *
 *    The custom modules (custom/) know nothing of the engine; this file, the only one that does, runs them from the
 *    console's overrides (wide.c: start_area_layers, spawn_enemies; wide_turtles.c: turtle_run_all). Each entry point
 *    does nothing unless the custom stage is on, so the game with it off is as it was (HASHCHECK).
 *
 *    A stage borrows one or two areas of the game's (the registry's host_stage, where its waves are, and end_stage, its
 *    end room). Over two, the game's own walk, scroll and area change stay, and the waves only hold the camera. Its state is a few static variables, outside the work RAM and so
 *    outside tmnt_state_hash(), which is why a LAN game refuses it.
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
#define DRILL_NO_STEP           5u       /* a drill_arrival_step run_drill_arrival does nothing on */
#define BOSS_MUSIC              0x64u    /* as the game starts it for its own */
#define END_ROOM_CAMERA         0xA000u  /* layer B's x at the apartment's end (where its drill starts) */

static uint32_t origin;               /* layer B's x as the area starts: the stage's camera 0 */
static bool list_skip_pending;        /* one area: it has started and its spawn list is not yet set aside */
static uint32_t soldier_record;       /* the spawn list's first Foot soldier's record, the waves' pattern (0: none) */
static uint32_t tracked[WAVE_MAX];    /* the object slots of the wave's enemies that are alive */
static int tracked_count;
static int pending_spawns;            /* the wave's enemies not yet put in (no free object slot) */
static bool boss_in;                  /* the end room: our boss has come in (the drill's taken out, or no drill) */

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
	if (!two_areas())    /* (over two, the list may already be set aside: set_spawn_list_aside's) */
	{
		list_skip_pending = true;    /* (spawn_next is set later, by start_area_spawns) */
		soldier_record = 0;
	}
	tracked_count = 0;
	pending_spawns = 0;
	boss_in = false;
	custom_boss_reset();
	custom_art_load();    /* (put back where custom_stage_stop is called) */
	/* no drill: its step is one the game does nothing on, and drill_arrival stays 0, so the area is never beaten */
	if (!ops->drill && stage != custom_stage_current()->host_stage)
		drill_arrival_step = DRILL_NO_STEP;
	if (ops->area_start != NULL)
		ops->area_start();
}

/* The spawn list's enemies are not the stage's: the list's first Foot soldier's record is kept as the waves' pattern and
   its next record moved to its end, so the game's own spawn_enemies puts in none. Over two areas, before every one of
   the game's: an area's list is set, and first read, before start_area_layers says the area has started (so a stage
   of one area, set aside once after that, would have the list's first enemies still; neither stage is one now) */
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
	list_skip_pending = false;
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
	if (two_areas() || list_skip_pending)
		set_spawn_list_aside();
	if (scene != SCENE_PLAY)
		return;
	if (stage != custom_stage_current()->host_stage)
	{
		end_room(ops);    /* (no waves in it) */
		return;
	}
	count_defeated(ops);
	if (ops->frame != NULL)
		ops->frame((int32_t)(LAYER(LAYER_B)->x - origin));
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
	/* one area: the waves all beaten and the camera at the stage's end, the boss (over two, end_room's) */
	if (!two_areas())
		custom_boss_update(ops->waves_done() && ops->enemies_alive() == 0 && pending_spawns == 0
			&& (fx_t)(LAYER(LAYER_B)->x - origin) >= ops->camera_limit());
}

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

/* The screen may not scroll past 'limit': the layers all take it, not the segment's own (1328 for the street's) */
static void set_camera_limit(uint32_t limit)
{
	LAYER(WORKING_LAYER)->x_max = limit;
	LAYER(LAYER_A)->x_max = limit;
	LAYER(LAYER_B)->x_max = limit;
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
		/* one borrowed area is the whole stage: its later scroll segments never begin, and our limit is its end */
		if (scroll_segment != 0u)
		{
			scroll_segment = 0u;
			start_scroll_segment();
		}
		set_camera_limit(origin + (uint32_t)ops->camera_limit());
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
		if (slot != IDLE_OBJECT_SLOT && !waves_own && (OBJECT(object)->flags & 1u) != 0u)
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
