#ifndef TMNT_BOSS_THROWER_H
#define TMNT_BOSS_THROWER_H

#include <stdbool.h>
#include <stdint.h>
#include "entities/fixed.h"

/* The snow stage's boss (SPIKE_04_BOSSES.md): he walks up to his target, across and in depth, and swipes close up. */

typedef enum { THROWER_IDLE, THROWER_WALK, THROWER_SWIPE, THROWER_HURT, THROWER_DEFEATED } thrower_mode;

#define THROWER_MAX_HEALTH      48
#define THROWER_IDLE_FRAMES     45
#define THROWER_WALK_FRAMES     120
#define THROWER_SWIPE_FRAMES    30
#define THROWER_SWIPE_FROM      10        /* live: SWIPE_FROM <= timer < SWIPE_UNTIL */
#define THROWER_SWIPE_UNTIL     20
#define THROWER_SWIPE_WAIT      40        /* frames after a swipe before the next */
#define THROWER_HURT_FRAMES     30
#define THROWER_HITS_BACK       3         /* every third hit is answered with a swipe that cannot be interrupted */
#define THROWER_WALK_X          0x100
#define THROWER_WALK_Y          0x80
#define THROWER_REACH_X         FX(50)
#define THROWER_REACH_Y         FX(8)

typedef struct {
    fx_t pos_x, pos_y;                  /* pos_y is depth on the floor */
    fx_t min_x, max_x, min_y, max_y;
    uint16_t timer, swipe_wait;         /* timer: frames spent in the current mode */
    uint8_t mode, health, hits_taken, strike_back;
    int8_t facing;                      /* -1 left, +1 right */
} boss_thrower;

void thrower_init(boss_thrower *t, fx_t x, fx_t y);   /* IDLE, full health, facing -1, counters 0, arena INT32_MIN..MAX */
void thrower_set_arena(boss_thrower *t, fx_t min_x, fx_t max_x, fx_t min_y, fx_t max_y);
void thrower_update(boss_thrower *t, fx_t target_x, fx_t target_y);   /* one frame */
bool thrower_take_hit(boss_thrower *t, uint8_t damage);    /* false if ignored */
bool thrower_swipe_live(const boss_thrower *t);

#endif /* TMNT_BOSS_THROWER_H */
