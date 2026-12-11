/*
 * The custom stage's boss on the screen (Bolt 02, SPIKE_02_BOSS.md): Tora, once SNOWY CENTRAL PARK's waves are beaten.
 *
 *    Tora is no engine object: custom/bosses/boss_tora.c holds his state (a static struct) and moves him a frame at a
 *    time; this file puts him in the game's world. Each spawn_enemies frame he is updated toward the nearest live turtle
 *    (custom_glue_spawn), and at the end of draw_sprites his picture is written into free sprite entries
 *    (custom_boss_draw: his pose's cells are the art custom_art.c loaded, bank 8). He keeps the engine's world
 *    coordinates (the objects' x and y, 24.8); a live turtle's screen position gives his.
 *
 *    He does not depth-sort against the turtles (a free entry's priority is whatever it was preset to) and has no
 *    shadow: accepted limits (SPIKE_02_BOSS).
 */
#include "console_internal.h"

#include "bosses/boss_tora.h"
#include "bosses/tora_sprite.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#define TURTLE_SLOTS        4
#define SPRITE_ENTRY_BYTES  8u
#define SPRITE_ENTRIES      (TMNT_SPRITE_RAM_SIZE / SPRITE_ENTRY_BYTES)
#define SPRITE_ACTIVE       0x80u
#define SPRITE_CENTRE       32       /* a 64 pixel picture: x_reg is its centre less this (the bitmap's left is x_reg - 96) */
#define SPRITE_FEET         64       /* y_reg is the ground line's plus this and the height (the bitmap's top is 256 - y_reg) */
/* The screen's 320 pixels in the turtles' screen x (a picture's x less 96), less half Tora's width each side: he stays
   whole on it */
#define ARENA_LEFT          ((96 + 32) << 8)
#define ARENA_RIGHT         ((96 + 320 - 32) << 8)
#define START_X             (ARENA_RIGHT - (16 << 8))    /* (at the right of the screen) */

static boss_tora tora;
static bool present;

void custom_boss_reset(void)
{
	present = false;
}

/* The nearest live turtle to 'x' (24.8): its object, or 0 */
static uint32_t closest_live_turtle(fx_t x)
{
	uint32_t found = 0;
	int32_t best = 0;

	for (uint32_t slot = 0; slot < TURTLE_SLOTS; slot++)
	{
		const uint32_t object = OBJECT_ADDRESS(slot);
		int32_t distance = (int32_t)OBJECT(object)->x - (int32_t)x;

		if ((OBJECT(object)->flags & 1u) == 0u)
			continue;
		if (distance < 0)
			distance = -distance;
		if (found == 0 || distance < best)
		{
			found = object;
			best = distance;
		}
	}
	return found;
}

/* Called as each spawn_enemies frame of the custom stage's play runs: Tora comes in once 'ready' (the waves beaten and
   the camera at its end), then moves toward the nearest turtle */
void custom_boss_update(bool ready)
{
	uint32_t turtle;

	if (!present && !ready)
		return;
	if ((turtle = closest_live_turtle(present ? (fx_t)tora.pos_x : (fx_t)START_X)) == 0)
		return;    /* (no turtle alive) */
	if (!present)
	{
		tora_init(&tora, (fx_t)START_X, (fx_t)OBJECT(turtle)->y);
		tora_set_arena(&tora, (fx_t)ARENA_LEFT, (fx_t)ARENA_RIGHT);
		present = true;
	}
	tora_update(&tora, (fx_t)OBJECT(turtle)->x);
}

/* The first sprite entry from 'from' that is not in use, or SPRITE_ENTRIES */
static unsigned free_entry(unsigned from)
{
	for (unsigned entry = from; entry < SPRITE_ENTRIES; entry++)
		if ((tmnt_board.sprite_ram[entry * SPRITE_ENTRY_BYTES] & SPRITE_ACTIVE) == 0u)
			return entry;
	return SPRITE_ENTRIES;
}

/* One picture of Tora's, centred on the world position 'x' (24.8) at the height 'height' (24.8): the 4 by 4 cells of
   the pose, written into the first free entry from 'from'; the entry after it, or SPRITE_ENTRIES if none was free */
static unsigned put_picture(unsigned from, uint32_t turtle, fx_t x, fx_t height, uint8_t pose)
{
	const unsigned entry = free_entry(from);
	uint8_t *const at = &tmnt_board.sprite_ram[entry * SPRITE_ENTRY_BYTES];
	const int screen_x = (int)OBJECT(turtle)->screen_x - (int)(OBJECT(turtle)->x >> 8) + (int)(x >> 8);
	const int screen_y = (int)((OBJECT(turtle)->screen_y & 0xFF00u) | (((uint32_t)tora.pos_y >> 8) & 0xFFu));

	if (entry >= SPRITE_ENTRIES)
		return SPRITE_ENTRIES;
	sprite_entry_encode(at, at[0] & 0x7Fu, (uint16_t)(TORA_FIRST_CELL + pose * 16u), SPRITE_SIZE_4X4, TORA_SPRITE_BANK,
		screen_x - SPRITE_CENTRE, screen_y + (int)(height >> 8) + SPRITE_FEET, tora.facing == 1);
	return entry + 1u;
}

/* The end of draw_sprites: Tora, and his breath while it is live */
void custom_boss_draw(void)
{
	uint32_t turtle;
	unsigned next;

	if (!present || !custom_glue_active() || (turtle = closest_live_turtle((fx_t)tora.pos_x)) == 0)
		return;
	next = put_picture(0, turtle, (fx_t)tora.pos_x, (fx_t)tora.pos_height, tora_pose(&tora));
	if (tora.breath_live && next < SPRITE_ENTRIES)
		put_picture(next, turtle, (fx_t)tora.breath_x, (fx_t)tora.pos_height, TORA_POSE_PUFF);
}
