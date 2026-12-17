/*
 * The Dojo's boss on the screen (Bolt 03, SPIKE_03_SHOGUN.md): Shogun, at HIGH-TECH DOJO's corridor's end.
 *
 *    As custom_boss.c's Tora: no engine object, custom/bosses/boss_brawler.c holds his state (a static struct) and moves him a
 *    frame at a time; this file puts him in the game's world. Each spawn_enemies frame he is updated toward the nearest live
 *    turtle (custom_glue_spawn), and at the end of draw_sprites his pose's cells (the art custom_art.c loaded, bank 8) are
 *    written into free sprite entries by the helpers custom_boss.c shares (custom_put_picture, custom_reference_turtle).
 *    He does not depth-sort against the turtles and has no shadow: accepted limits, as Tora's.
 *
 *    The hits both ways are ours too (shogun_boss_hits, before the game draws), through the helpers custom_boss.c shares: the
 *    turtles' attack frames against his body, his strike and charge against theirs. When he is defeated the game ends and the
 *    console returns to its menu (shogun_boss_leave).
 *
 */
#include "console_internal.h"

#include "bosses/boss_brawler.h"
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
#define STRIKE_DAMAGE       3
#define CHARGE_REACTION     4u       /* knocked down */
#define STRIKE_REACTION     4u
#define WALK_POSE_FRAMES    8        /* each of the two walking pictures */

static boss_brawler shogun;
static bool present;
static unsigned defeated_frames;
static unsigned strike_hurts, charge_hurts;    /* the hits of his that landed, for the test (describe) */

static void shogun_boss_reset(void)
{
	present = false;
	defeated_frames = 0;
	strike_hurts = 0;
	charge_hurts = 0;
}

/* Still walking in: not yet whole on the screen */
static bool coming_in(void)
{
	return shogun.pos_x > (fx_t)CUSTOM_ARENA_RIGHT;
}

/* Each spawn_enemies frame of the stage: Shogun comes in once 'ready' (the screen at the corridor's end), walking in from
   the right, then goes for the nearest live turtle. Until he is in, his arena reaches as far right as he still is (a
   walk is clamped to it at once), he heads for its left end whatever the turtle's x, and no charge is due. With no turtle
   alive he waits */
static void shogun_boss_update(bool ready)
{
	uint32_t turtle;
	fx_t target_x;

	if (!present && !ready)
		return;
	turtle = custom_closest_live_turtle(present ? (fx_t)shogun.pos_x : (fx_t)START_X);
	if (turtle == 0 && !present)
		return;    /* (no turtle alive to come in on) */
	if (!present)
	{
		brawler_init(&shogun, (fx_t)START_X, (fx_t)OBJECT(turtle)->y);
		shogun.mode = BRAWLER_WALK;    /* (walking from his first frame) */
		present = true;
	}
	brawler_set_arena(&shogun, (fx_t)CUSTOM_ARENA_LEFT, coming_in() ? shogun.pos_x : (fx_t)CUSTOM_ARENA_RIGHT,
		(fx_t)CUSTOM_ARENA_FRONT, (fx_t)CUSTOM_ARENA_BACK);
	if (turtle != 0)
	{
		target_x = (fx_t)OBJECT(turtle)->x;
		if (coming_in())
		{
			target_x = (fx_t)CUSTOM_ARENA_LEFT;
			shogun.charge_wait = BRAWLER_CHARGE_WAIT;
		}
		brawler_update(&shogun, target_x, (fx_t)OBJECT(turtle)->y);
	}
	if (shogun.mode == BRAWLER_DEFEATED)
		defeated_frames++;
}

static bool shogun_hit_by(uint8_t damage)
{
	return brawler_take_hit(&shogun, damage);
}

/* Before draw_sprites: the turtles' attacks on him, and his strike and charge on them */
static void shogun_boss_hits(void)
{
	const hit_body body = { BODY_HALF_WIDTH, BODY_HEIGHT, BODY_DEPTH };
	int screen_x, screen_y;

	if (!present || !custom_glue_active())
		return;
	custom_screen_position(custom_reference_turtle((fx_t)shogun.pos_x), (fx_t)shogun.pos_x, (fx_t)shogun.pos_y, &screen_x,
		&screen_y);
	if (!coming_in())    /* (hit while walking in, he would stay half out) */
		custom_turtles_hit_boss(screen_x, screen_y, 0, body, shogun_hit_by);
	if (brawler_charge_live(&shogun))
	{
		const hit_attack charge = { 20, 0, 20, 48, 12 };

		if (custom_attack_turtles(charge, shogun.facing < 0, screen_x, screen_y, 0, CHARGE_REACTION, CHARGE_DAMAGE))
			charge_hurts++;
	}
	if (brawler_strike_live(&shogun))
	{
		const hit_attack strike = { 32, 8, 28, 40, 12 };

		if (custom_attack_turtles(strike, shogun.facing < 0, screen_x, screen_y, 0, STRIKE_REACTION, STRIKE_DAMAGE))
			strike_hurts++;
	}
}

/* His picture's pose: the old slash's is his strike */
static uint8_t pose(void)
{
	switch (shogun.mode)
	{
	case BRAWLER_WALK:
		return (shogun.timer / WALK_POSE_FRAMES) % 2u == 0u ? SHOGUN_POSE_WALK_A : SHOGUN_POSE_WALK_B;
	case BRAWLER_STRIKE:
		return SHOGUN_POSE_SLASH;
	case BRAWLER_CHARGE:
		return SHOGUN_POSE_CHARGE;
	case BRAWLER_HURT:
		return SHOGUN_POSE_HURT;
	case BRAWLER_DEFEATED:
		return SHOGUN_POSE_DOWN;
	default:
		return SHOGUN_POSE_IDLE;
	}
}

/* The end of draw_sprites: Shogun */
static void shogun_boss_draw(void)
{
	if (!present || !custom_glue_active())
		return;
	custom_put_picture(0, custom_reference_turtle((fx_t)shogun.pos_x), (fx_t)shogun.pos_x, (fx_t)shogun.pos_y, 0,
		pose(), SHOGUN_FIRST_CELL, SHOGUN_SPRITE_BANK, shogun.facing == 1);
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

/* console_describe's text for a headless run: his hit points, mode and x (pixels), and how many turtles his strike and his
   charge have hurt; nothing before he is in */
static void shogun_boss_describe(char *text, size_t size)
{
	if (present && size > 0)
		snprintf(text, size, ", shogun hit points %u mode %u x %d, hurt by strike %u charge %u", (unsigned)shogun.health,
			(unsigned)shogun.mode, (int)(shogun.pos_x >> 8), strike_hurts, charge_hurts);
	else if (size > 0)
		text[0] = '\0';
}

const custom_boss_ops shogun_boss_ops = { shogun_boss_reset, shogun_boss_update, shogun_boss_hits, shogun_boss_draw,
	shogun_boss_describe, shogun_boss_leave };
