/*
 * The custom stage's boss on the screen (Bolt 02, SPIKE_02_BOSS.md): Tora, out of the drill at SNOWY CENTRAL PARK's corridor's end.
 *
 *    Tora is no engine object: custom/bosses/boss_thrower.c holds his state (a static struct) and moves him a frame at a
 *    time; this file puts him in the game's world. Each spawn_enemies frame he is updated toward the nearest live turtle
 *    (custom_glue_spawn), and at the end of draw_sprites his picture is written into free sprite entries
 *    (custom_boss_draw: his pose's cells are the art custom_art.c loaded, bank 8). He keeps the engine's world
 *    coordinates (the objects' x and y, 24.8); a live turtle's screen position gives his.
 *
 *    The hits both ways are ours too (custom_boss_hits, before the game draws): the turtles' attack frames against his
 *    body, and his swipe and ball of ice against theirs, by custom/entities/hitbox.c, the game's own formula; a turtle he
 *    hits is put into its hit routine as check_attacks puts one. When he is defeated the game ends and the console
 *    returns to its menu (custom_boss_leave).
 *
 *    He does not depth-sort against the turtles (a free entry's priority is whatever it was preset to) and has no
 *    shadow: accepted limits (SPIKE_02_BOSS).
 */
#include "console_internal.h"

#include "bosses/boss_thrower.h"
#include "bosses/tora_sprite.h"
#include "entities/hitbox.h"
#include "custom_stage.h"    /* (before game.h: ram.h's names are macros) */
#include "game.h"
#include "tmnt/machine.h"

#include <stdio.h>
#include <string.h>

#define TURTLE_SLOTS        4
#define SCENE_PLAY          4u       /* the game's scene of its play */
#define SPRITE_ENTRY_BYTES  8u
#define SPRITE_ENTRIES      (TMNT_SPRITE_RAM_SIZE / SPRITE_ENTRY_BYTES)
#define SPRITE_ACTIVE       0x80u
#define SPRITE_CENTRE       32       /* a 64 pixel picture: x_reg is its centre less this (the bitmap's left is x_reg - 96) */
#define SPRITE_FEET         64       /* y_reg is the ground line's plus this and the height (the bitmap's top is 256 - y_reg) */
/* The screen's 320 pixels in the turtles' screen x (a picture's x less 96), less half Tora's width each side: he stays
   whole on it */
#define ARENA_LEFT          CUSTOM_ARENA_LEFT
#define ARENA_RIGHT         CUSTOM_ARENA_RIGHT
/* The park's drill's doorway, as tools/make_park_art.py draws it with the camera at the corridor's end: its middle in
   the turtles' screen x and its floor in depth. Tora comes out of it forward to ENTER_TO */
#define DOOR_X              (246 << 8)
#define DOOR_DEPTH          (88 << 8)
#define ENTER_TO            (56 << 8)

#define BODY_HALF_WIDTH     20       /* Tora's body */
#define BODY_HEIGHT         56
#define BODY_DEPTH          8
#define DEFEATED_FRAMES     CUSTOM_DEFEATED_FRAMES
#define WALK_POSE_FRAMES    8        /* each of the two walking pictures */
#define TURTLE_HIT_FLAG     8u       /* a turtle's attack that landed */
#define TURTLE_HITTABLE     2u
#define TURTLE_ATTACKING    4u
#define TURTLE_FACING_LEFT  0x40u
#define HIT_ROUTINE         4u       /* a turtle's hit routine */
#define SWIPE_DAMAGE       3         /* of a turtle's 3 per bar: one bar */
#define BALL_DAMAGE        2
#define SWIPE_REACTION     4u        /* knocked down */
#define BALL_REACTION      4u
#define ATTACKER_OBJECT    49u       /* the object turtle_hit reads its hit sound from (an unused slot's) */
#define KNOCK_RIGHT        0x80u     /* the hit's top bit set throws the turtle right, clear left, whichever way it faces (turtle_hit) */

static boss_thrower tora;
static bool present;
static unsigned defeated_frames;
static unsigned swipe_hurts, ball_hurts;    /* the hits of his that landed, for the test (custom_boss_describe) */

static void tora_boss_reset(void)
{
	present = false;
	defeated_frames = 0;
	swipe_hurts = 0;
	ball_hurts = 0;
}

/* The nearest live turtle to 'x' (24.8): its object, or 0 */
uint32_t custom_closest_live_turtle(fx_t x)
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

/* The turtle whose screen position Tora's is read from: the nearest live one, or turtle 0's however it is (between a
   turtle's death and its coming back none is alive for a frame; its x and screen x still differ by the same, so he
   is drawn and keeps his place meanwhile) */
uint32_t custom_reference_turtle(fx_t x)
{
	const uint32_t live = custom_closest_live_turtle(x);

	return live != 0 ? live : OBJECT_ADDRESS(0);
}

/* Called as each spawn_enemies frame of the custom stage runs: Tora comes in once 'ready' (the waves beaten and the camera at the
   corridor's end: custom_glue.c), out of the drill's doorway, then goes for the nearest turtle. With none alive he waits
   (his own place given as the target would be in reach, and he would swipe at nothing) */
static void tora_boss_update(bool ready)
{
	uint32_t turtle;

	if (!present && !ready)
		return;
	turtle = custom_closest_live_turtle(present ? (fx_t)tora.pos_x : (fx_t)DOOR_X);
	if (turtle == 0 && !present)
		return;    /* (no turtle alive to come in on) */
	if (!present)
	{
		thrower_init(&tora, (fx_t)DOOR_X, (fx_t)DOOR_DEPTH);
		thrower_set_arena(&tora, (fx_t)ARENA_LEFT, (fx_t)ARENA_RIGHT, (fx_t)CUSTOM_ARENA_FRONT, (fx_t)CUSTOM_ARENA_BACK);
		thrower_enter(&tora, (fx_t)ENTER_TO);
		present = true;
	}
	if (turtle != 0)
		thrower_update(&tora, (fx_t)OBJECT(turtle)->x, (fx_t)OBJECT(turtle)->y);
	if (tora.mode == THROWER_DEFEATED)
		defeated_frames++;
}

/* The first sprite entry from 'from' that is not in use, or SPRITE_ENTRIES */
static unsigned free_entry(unsigned from)
{
	for (unsigned entry = from; entry < SPRITE_ENTRIES; entry++)
		if ((tmnt_board.sprite_ram[entry * SPRITE_ENTRY_BYTES] & SPRITE_ACTIVE) == 0u)
			return entry;
	return SPRITE_ENTRIES;
}

/* A boss's world position (24.8 x, y) on the screen as a live turtle shows its own: the pixels */
void custom_screen_position(uint32_t turtle, fx_t x, fx_t y, int *screen_x, int *screen_y)
{
	*screen_x = (int)OBJECT(turtle)->screen_x - (int)(OBJECT(turtle)->x >> 8) + (int)(x >> 8);
	*screen_y = (int)((OBJECT(turtle)->screen_y & 0xFF00u) | (((uint32_t)y >> 8) & 0xFFu));
}

/* One picture of a boss's, centred on the world position 'x', 'y' (24.8) at the height 'height' (24.8): the 4 by 4 cells
   of the pose (cells first_cell + pose * 16, palette bank 'bank'), written into the first free entry from 'from'; the
   entry after it, or SPRITE_ENTRIES if none was free. 'flip': the art faces left and he faces right */
unsigned custom_put_picture(unsigned from, uint32_t turtle, fx_t x, fx_t y, fx_t height, uint8_t pose,
	unsigned first_cell, unsigned bank, bool flip)
{
	const unsigned entry = free_entry(from);
	uint8_t *const at = &tmnt_board.sprite_ram[entry * SPRITE_ENTRY_BYTES];
	int screen_x, screen_y;

	if (entry >= SPRITE_ENTRIES)
		return SPRITE_ENTRIES;
	custom_screen_position(turtle, x, y, &screen_x, &screen_y);
	sprite_entry_encode(at, at[0] & 0x7Fu, (uint16_t)(first_cell + pose * 16u), SPRITE_SIZE_4X4, bank,
		screen_x - SPRITE_CENTRE, screen_y + (int)(height >> 8) + SPRITE_FEET, flip);
	return entry + 1u;
}

/* His picture's pose: the old leap's is his catch, the old breath's his swipe and throw */
static uint8_t pose(void)
{
	switch (tora.mode)
	{
	case THROWER_ENTER:
		if (tora.timer <= THROWER_ENTER_WAIT)
			return TORA_POSE_IDLE;
		/* fall through */
	case THROWER_WALK:
		return (tora.timer / WALK_POSE_FRAMES) % 2u == 0u ? TORA_POSE_WALK_A : TORA_POSE_WALK_B;
	case THROWER_SWIPE:
	case THROWER_THROW:
		return TORA_POSE_BREATH;
	case THROWER_CATCH:
		return TORA_POSE_LEAP;
	case THROWER_HURT:
		return TORA_POSE_HURT;
	case THROWER_DEFEATED:
		return TORA_POSE_DOWN;
	default:
		return TORA_POSE_IDLE;
	}
}

/* The end of draw_sprites: Tora, and his ball of ice while there is one */
static void tora_boss_draw(void)
{
	uint32_t turtle;
	unsigned next;

	if (!present || !custom_glue_active())
		return;
	turtle = custom_reference_turtle((fx_t)tora.pos_x);
	next = custom_put_picture(0, turtle, (fx_t)tora.pos_x, (fx_t)tora.pos_y, 0, pose(), TORA_FIRST_CELL,
		TORA_SPRITE_BANK, tora.facing == 1);
	if (tora.ice != ICE_NONE && next < SPRITE_ENTRIES)
		custom_put_picture(next, turtle, (fx_t)tora.ice_x, (fx_t)tora.ice_y, (fx_t)tora.ice_height, TORA_POSE_PUFF,
			TORA_FIRST_CELL, TORA_SPRITE_BANK, false);
}

/* A turtle's hit, as check_attacks does it: its hit routine, the attacker's reaction, and the damage from its health. The
   damage is taken from the bar's thirds ('health'); when they run out a bar goes, and turtle_hit fills the thirds again
   as the reaction ends. With no bar left the turtle is out */
static void hurt_turtle(uint32_t turtle, uint8_t reaction, uint8_t damage, bool thrown_right)
{
	OBJECT(turtle)->flags &= (uint8_t)~TURTLE_HITTABLE;
	OBJECT(turtle)->hit_routine = (uint16_t)(((uint32_t)OBJECT(turtle)->routine << 8u) | OBJECT(turtle)->state);
	OBJECT(turtle)->routine = HIT_ROUTINE;
	OBJECT(turtle)->state = 0u;
	OBJECT(turtle)->turtle.hit_by = OBJECT_ADDRESS(ATTACKER_OBJECT);
	OBJECT(turtle)->hit = (uint8_t)(reaction | (thrown_right ? KNOCK_RIGHT : 0u));
	if (OBJECT(turtle)->health > damage)
		OBJECT(turtle)->health = (uint8_t)(OBJECT(turtle)->health - damage);
	else
	{
		OBJECT(turtle)->health = 0u;
		if (OBJECT(turtle)->health_bars > 0u)
			OBJECT(turtle)->health_bars--;
	}
}

/* A boss's attack against the turtles: the first it reaches is hurt (as check_attacks does: one a frame); true if one was.
   The boss is at the screen position (screen_x, screen_y) and 'height' (pixels); 'flipped': it faces left */
bool custom_attack_turtles(hit_attack attack, bool flipped, int screen_x, int screen_y, int height, uint8_t reaction,
	uint8_t damage)
{
	for (uint32_t slot = 0; slot < TURTLE_SLOTS; slot++)
	{
		const uint32_t turtle = OBJECT_ADDRESS(slot);
		const uint32_t box = body_boxes_ADDRESS + (int16_t)ANIMATION_FRAME(OBJECT(turtle)->frame)->body_box;
		hit_pos from, at;
		hit_body body;

		if ((OBJECT(turtle)->flags & (1u | TURTLE_HITTABLE)) != (1u | TURTLE_HITTABLE))
			continue;
		from.x = (int16_t)screen_x;
		from.y = (int16_t)screen_y;
		from.height = (int16_t)height;
		at.x = (int16_t)OBJECT(turtle)->screen_x;
		at.y = (int16_t)OBJECT(turtle)->screen_y;
		at.height = (int16_t)OBJECT(turtle)->height_whole;
		body.half_width = BODY_BOX(box)->half_width;
		body.height = BODY_BOX(box)->height;
		body.depth = (int16_t)OBJECT(turtle)->depth;
		if (hitbox_overlap(from, flipped, attack, at, body))
		{
			hurt_turtle(turtle, reaction, damage, screen_x < (int)OBJECT(turtle)->screen_x);    /* (thrown away from the boss) */
			return true;
		}
	}
	return false;
}

/* The turtles' attacks on a boss at (screen_x, screen_y), 'height' pixels, with the body 'body': each attacking turtle
   whose attack frame overlaps it deals its damage through 'take_hit' (false: ignored), and its hit flag is set when it
   landed */
void custom_turtles_hit_boss(int screen_x, int screen_y, int height, hit_body body, bool (*take_hit)(uint8_t damage))
{
	for (uint32_t slot = 0; slot < TURTLE_SLOTS; slot++)
	{
		const uint32_t turtle = OBJECT_ADDRESS(slot);
		const struct attack_frame *const frame = ATTACK_FRAME(OBJECT(turtle)->frame);
		hit_attack attack;
		hit_pos from, at;

		if ((OBJECT(turtle)->flags & (1u | TURTLE_ATTACKING)) != (1u | TURTLE_ATTACKING) || frame->attack_depth < 0)
			continue;
		attack.x = frame->attack_x;
		attack.y = frame->attack_y;
		attack.width = frame->attack_width;
		attack.height = frame->attack_height;
		attack.depth = frame->attack_depth;
		from.x = (int16_t)OBJECT(turtle)->screen_x;
		from.y = (int16_t)OBJECT(turtle)->screen_y;
		from.height = (int16_t)OBJECT(turtle)->height_whole;
		at.x = (int16_t)screen_x;
		at.y = (int16_t)screen_y;
		at.height = (int16_t)height;
		if (hitbox_overlap(from, (OBJECT(turtle)->flags & TURTLE_FACING_LEFT) != 0u, attack, at, body)
			&& take_hit((uint8_t)OBJECT(turtle)->damage))
			OBJECT(turtle)->flags |= TURTLE_HIT_FLAG;
	}
}

static bool tora_hit_by(uint8_t damage)
{
	return thrower_take_hit(&tora, damage);
}

/* Before draw_sprites (SPIKE_04_BOSSES "For the glue"): the turtles' attacks on Tora, and his swipe and ball on them */
static void tora_boss_hits(void)
{
	uint32_t reference;
	int screen_x, screen_y;
	const hit_body body = { BODY_HALF_WIDTH, BODY_HEIGHT, BODY_DEPTH };

	if (!present || !custom_glue_active())
		return;
	reference = custom_reference_turtle((fx_t)tora.pos_x);
	custom_screen_position(reference, (fx_t)tora.pos_x, (fx_t)tora.pos_y, &screen_x, &screen_y);
	custom_turtles_hit_boss(screen_x, screen_y, 0, body, tora_hit_by);
	if (thrower_swipe_live(&tora))
	{
		const hit_attack swipe = { 32, 8, 28, 40, 12 };

		if (custom_attack_turtles(swipe, tora.facing < 0, screen_x, screen_y, 0, SWIPE_REACTION, SWIPE_DAMAGE))
			swipe_hurts++;
	}
	if (thrower_ice_live(&tora))    /* (falling or flying, where it is) */
	{
		const hit_attack ball = { 0, 0, 12, 16, 12 };

		custom_screen_position(reference, (fx_t)tora.ice_x, (fx_t)tora.ice_y, &screen_x, &screen_y);
		if (custom_attack_turtles(ball, false, screen_x, screen_y, (int)(tora.ice_height >> 8), BALL_REACTION, BALL_DAMAGE))
		{
			thrower_ice_struck(&tora);
			ball_hurts++;
		}
	}
}

/* Each frame, between the game's frames (console_controls): once Tora has been down long enough the game ends and the
   console returns to its menu (console_quit_game; its game over stops the stage and restores the art). The area is
   not let end: the game would go on to April's kidnap */
static void tora_boss_leave(void)
{
	if (!present || custom_stage_current() == NULL || game_state != GAME_STATE_GAME
		|| defeated_frames < DEFEATED_FRAMES)
		return;
	console_quit_game();
	present = false;
}

/* console_describe's text for a headless run (tests/custom/check_stage.py): Tora's health and mode, how many turtles his
   swipe and his ball have hurt, and the ball (thrower_ice, its height); nothing before he is in */
static void tora_boss_describe(char *text, size_t size)
{
	if (present && size > 0)
		snprintf(text, size, ", tora health %u mode %u, hurt by swipe %u ball %u, ice %u at %d, stands %d %d",
			(unsigned)tora.health, (unsigned)tora.mode, swipe_hurts, ball_hurts, (unsigned)tora.ice,
			(int)(tora.ice_height >> 8), (int)(tora.pos_x >> 8), (int)(tora.pos_y >> 8));
	else if (size > 0)
		text[0] = '\0';
}

const custom_boss_ops tora_boss_ops = { tora_boss_reset, tora_boss_update, tora_boss_hits, tora_boss_draw,
	tora_boss_describe, tora_boss_leave };

/* The entry points (console_internal.h) go to the active stage's boss (custom_stages.c) */
void custom_boss_reset(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops != NULL && ops->boss != NULL)
		ops->boss->reset();
}

void custom_boss_update(bool ready)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops != NULL && ops->boss != NULL)
		ops->boss->update(ready);
}

void custom_boss_draw(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops != NULL && ops->boss != NULL)
		ops->boss->draw();
}

void custom_boss_hits(void)
{
	const custom_stage_ops *ops = custom_stage_on();

	if (ops != NULL && ops->boss != NULL)
		ops->boss->hits();
}

/* (the selected stage's, whether or not the game is on its host: as it was) */
void custom_boss_leave(void)
{
	const custom_stage_ops *ops = custom_stage_ops_current();

	if (ops != NULL && ops->boss != NULL)
		ops->boss->leave();
}

void custom_boss_describe(char *text, size_t size)
{
	const custom_stage_ops *ops = custom_stage_ops_current();
	size_t length;

	if (size == 0)
		return;
	text[0] = '\0';
	if (ops == NULL)
		return;
	if (ops->boss != NULL)
		ops->boss->describe(text, size);
	length = strlen(text);
	if (ops->describe != NULL && length + 1 < size)    /* (the stage's own: its waves, after the boss's) */
		ops->describe(text + length, size - length);
}
