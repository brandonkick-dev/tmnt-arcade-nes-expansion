/*
 * The Dojo's boss on the screen (Bolt 03, SPIKE_03_SHOGUN.md): Shogun, once HIGH-TECH DOJO's waves are beaten.
 *
 *    As custom_boss.c's Tora: no engine object, custom/bosses/boss_shogun.c holds his state (a static struct) and moves him a
 *    frame at a time; this file puts him in the game's world. Each spawn_enemies frame he is updated toward the nearest live
 *    turtle (custom_glue_spawn), and at the end of draw_sprites his pose's cells (the art custom_art.c loaded, bank 8) are
 *    written into free sprite entries by the helpers custom_boss.c shares (custom_put_picture, custom_reference_turtle).
 *    He does not depth-sort against the turtles and has no shadow: accepted limits, as Tora's.
 *
 *    The hits both ways and his defeat are Task 3.14's.
 */
#include "console_internal.h"

#include "bosses/boss_shogun.h"
#include "bosses/shogun_sprite.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#include <stdio.h>

#define START_X    (CUSTOM_ARENA_RIGHT - (16 << 8))    /* (at the right of the screen) */

static boss_shogun shogun;
static bool present;

static void shogun_boss_reset(void)
{
	present = false;
}

/* Each spawn_enemies frame of the play: Shogun comes in once 'ready' (the waves beaten and the camera at its end), then
   moves toward the nearest live turtle */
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
		shogun_set_arena(&shogun, (fx_t)CUSTOM_ARENA_LEFT, (fx_t)CUSTOM_ARENA_RIGHT);
		present = true;
	}
	shogun_update(&shogun, turtle != 0 ? (fx_t)OBJECT(turtle)->x : (fx_t)shogun.pos_x);    /* (none alive: he stays) */
}

static void shogun_boss_hits(void)
{
}

/* The end of draw_sprites: Shogun */
static void shogun_boss_draw(void)
{
	if (!present || !custom_glue_active())
		return;
	custom_put_picture(0, custom_reference_turtle((fx_t)shogun.pos_x), (fx_t)shogun.pos_x, (fx_t)shogun.pos_y, 0,
		shogun_pose(&shogun), SHOGUN_FIRST_CELL, SHOGUN_SPRITE_BANK, shogun.facing == 1);
}

static void shogun_boss_leave(void)
{
}

/* console_describe's text for a headless run: his hit points, stance and x (pixels); nothing before he is in */
static void shogun_boss_describe(char *text, size_t size)
{
	if (present && size > 0)
		snprintf(text, size, ", shogun hit points %u stance %u x %d", (unsigned)shogun.hit_points,
			(unsigned)shogun.stance, (int)(shogun.pos_x >> 8));
	else if (size > 0)
		text[0] = '\0';
}

const custom_boss_ops shogun_boss_ops = { shogun_boss_reset, shogun_boss_update, shogun_boss_hits, shogun_boss_draw,
	shogun_boss_describe, shogun_boss_leave };
