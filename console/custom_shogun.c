/*
 * The Dojo's boss on the screen (Bolt 03, SPIKE_03_SHOGUN.md): Shogun, in HIGH-TECH DOJO's end room.
 *
 *    As custom_boss.c's Tora: no engine object, custom/bosses/boss_shogun.c holds his state (a static struct) and moves him a
 *    frame at a time; this file puts him in the game's world. Each spawn_enemies frame he is updated toward the nearest live
 *    turtle (custom_glue_spawn), and at the end of draw_sprites his pose's cells (the art custom_art.c loaded, bank 8) are
 *    written into free sprite entries by the helpers custom_boss.c shares (custom_put_picture, custom_reference_turtle).
 *    He does not depth-sort against the turtles and has no shadow: accepted limits, as Tora's.
 *
 *    The hits both ways are ours too (shogun_boss_hits, before the game draws), through the helpers custom_boss.c shares: the
 *    turtles' attack frames against his body, his charge and slash against theirs. When he is defeated the game ends and the
 *    console returns to its menu (shogun_boss_leave).
 *
 */
#include "console_internal.h"

#include "bosses/boss_shogun.h"
#include "bosses/shogun_sprite.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#include <stdio.h>

#define START_X    ((96 + 320 + 32) << 8)    /* (just past the screen's right edge: he walks in) */

#define BODY_HALF_WIDTH     20       /* his body */
#define BODY_HEIGHT         56
#define BODY_DEPTH          8
#define CHARGE_DAMAGE       3        /* of a turtle's 3 per bar */
#define SLASH_DAMAGE        2
#define CHARGE_REACTION     4u       /* knocked down */
#define SLASH_REACTION      2u       /* a stagger */

static boss_shogun shogun;
static bool present;
static unsigned defeated_frames;
static unsigned charge_hurts, slash_hurts;    /* the hits of his that landed, for the test (describe) */

static void shogun_boss_reset(void)
{
	present = false;
	defeated_frames = 0;
	charge_hurts = 0;
	slash_hurts = 0;
}

/* Each spawn_enemies frame of the end room: Shogun comes in once 'ready' (the screen at the room's end), walking in from
   the right, then moves toward the nearest live turtle. His arena reaches as far right as he still is, so that the walk
   takes him in and the clamp does not jump him there */
static void shogun_boss_update(bool ready)
{
	uint32_t turtle;

	if (!present && !ready)
		return;
	turtle = custom_closest_live_turtle(present ? (fx_t)shogun.pos_x : (fx_t)START_X);
	if (turtle == 0 && !present)
		return;    /* (no turtle alive to come in on) */
	if (!present)
	{
		shogun_init(&shogun, (fx_t)START_X, (fx_t)OBJECT(turtle)->y);
		shogun.stance = SHOGUN_PATROL_WALK;    /* (walking from his first frame; init leaves the timer at 0) */
		present = true;
	}
	shogun_set_arena(&shogun, (fx_t)CUSTOM_ARENA_LEFT,
		shogun.pos_x > (fx_t)CUSTOM_ARENA_RIGHT ? shogun.pos_x : (fx_t)CUSTOM_ARENA_RIGHT);
	shogun_update(&shogun, turtle != 0 ? (fx_t)OBJECT(turtle)->x : (fx_t)shogun.pos_x);    /* (none alive: he stays) */
	if (shogun.stance == SHOGUN_DEFEATED)
		defeated_frames++;
}

static bool shogun_hit_by(uint8_t damage)
{
	return shogun_take_hit(&shogun, damage);
}

/* Before draw_sprites: the turtles' attacks on him, and his charge and slash on them */
static void shogun_boss_hits(void)
{
	const hit_body body = { BODY_HALF_WIDTH, BODY_HEIGHT, BODY_DEPTH };
	int screen_x, screen_y;

	if (!present || !custom_glue_active())
		return;
	custom_screen_position(custom_reference_turtle((fx_t)shogun.pos_x), (fx_t)shogun.pos_x, (fx_t)shogun.pos_y, &screen_x,
		&screen_y);
	if (shogun.pos_x <= (fx_t)CUSTOM_ARENA_RIGHT)    /* (not while he is still walking in: hit there, he would stay half out) */
		custom_turtles_hit_boss(screen_x, screen_y, 0, body, shogun_hit_by);
	if (shogun.stance == SHOGUN_DEFEATED)
		return;
	if (shogun_charge_live(&shogun))
	{
		const hit_attack charge = { 20, 0, 20, 48, 12 };

		if (custom_attack_turtles(charge, shogun.facing < 0, screen_x, screen_y, 0, CHARGE_REACTION, CHARGE_DAMAGE))
			charge_hurts++;
	}
	if (shogun_slash_live(&shogun))
	{
		const hit_attack slash = { 32, 8, 28, 40, 12 };

		if (custom_attack_turtles(slash, shogun.facing < 0, screen_x, screen_y, 0, SLASH_REACTION, SLASH_DAMAGE))
			slash_hurts++;
	}
}

/* The end of draw_sprites: Shogun */
static void shogun_boss_draw(void)
{
	if (!present || !custom_glue_active())
		return;
	custom_put_picture(0, custom_reference_turtle((fx_t)shogun.pos_x), (fx_t)shogun.pos_x, (fx_t)shogun.pos_y, 0,
		shogun_pose(&shogun), SHOGUN_FIRST_CELL, SHOGUN_SPRITE_BANK, shogun.facing == 1);
}

/* Each frame, between the game's frames: once he has been down long enough the game ends (as custom_boss.c's Tora) */
static void shogun_boss_leave(void)
{
	if (!present || custom_stage_current() == NULL || game_state != GAME_STATE_GAME
		|| defeated_frames < CUSTOM_DEFEATED_FRAMES)
		return;
	console_quit_game();
	present = false;
}

/* console_describe's text for a headless run: his hit points, stance and x (pixels), and how many turtles his charge and his slash have hurt; nothing before he is in */
static void shogun_boss_describe(char *text, size_t size)
{
	if (present && size > 0)
		snprintf(text, size, ", shogun hit points %u stance %u x %d, hurt by charge %u slash %u",
			(unsigned)shogun.hit_points, (unsigned)shogun.stance, (int)(shogun.pos_x >> 8), charge_hurts, slash_hurts);
	else if (size > 0)
		text[0] = '\0';
}

const custom_boss_ops shogun_boss_ops = { shogun_boss_reset, shogun_boss_update, shogun_boss_hits, shogun_boss_draw,
	shogun_boss_describe, shogun_boss_leave };
