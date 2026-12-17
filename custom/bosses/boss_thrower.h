#ifndef TMNT_BOSS_THROWER_H
#define TMNT_BOSS_THROWER_H

#include <stdbool.h>
#include <stdint.h>
#include "entities/fixed.h"

/* The snow stage's boss (SPIKE_04_BOSSES.md): he walks up to his target, across and in depth, and swipes close up. After
 * a walk, or when one is due, a ball of ice drops on him from the ceiling: he catches it and throws it along his row. */

typedef enum { THROWER_IDLE, THROWER_WALK, THROWER_SWIPE, THROWER_CATCH, THROWER_THROW, THROWER_HURT,
               THROWER_DEFEATED, THROWER_ENTER } thrower_mode;
typedef enum { ICE_NONE, ICE_FALLING, ICE_HELD, ICE_FLYING } thrower_ice;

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
#define THROWER_THROW_FRAMES    45
#define THROWER_BALL_EVERY      240       /* a ball is due this long after the last, however near his target keeps */

#define THROWER_ENTER_WAIT      40        /* frames standing where he comes in from, before he steps out */

#define ICE_DROP_HEIGHT         FX(160)
#define ICE_FALL_SPEED          0x400
#define ICE_CATCH_HEIGHT        FX(48)
#define ICE_FLY_HEIGHT          FX(24)
#define ICE_SPEED               0x300
#define ICE_MARGIN              FX(64)    /* past the arena, the ball is gone */
#define ICE_RELEASE_FRAME       20

typedef struct {
    fx_t pos_x, pos_y;                  /* pos_y is depth on the floor */
    fx_t min_x, max_x, min_y, max_y;
    fx_t enter_y;                       /* the depth ENTER walks forward to */
    uint16_t timer, swipe_wait;         /* timer: frames spent in the current mode */
    uint16_t ball_wait;                 /* frames until a ball is due */
    uint8_t mode, health, hits_taken, strike_back;
    int8_t facing;                      /* -1 left, +1 right */
    fx_t ice_x, ice_y, ice_height, ice_vel_x;
    uint8_t ice;                        /* thrower_ice */
} boss_thrower;

void thrower_init(boss_thrower *t, fx_t x, fx_t y);   /* IDLE, full health, facing -1, counters 0 but ball_wait
                                                        (BALL_EVERY), arena INT32_MIN..MAX */
/* Set the arena right after init: in the default one a thrown ball is never gone, and no other drops */
void thrower_set_arena(boss_thrower *t, fx_t min_x, fx_t max_x, fx_t min_y, fx_t max_y);
/* Set after the arena: he comes in from a doorway at his place, standing ENTER_WAIT frames, then walking straight in
 * depth to 'to_y', and is IDLE there. Meanwhile he takes no hits and attacks nothing, and no ball is counted down */
void thrower_enter(boss_thrower *t, fx_t to_y);
void thrower_update(boss_thrower *t, fx_t target_x, fx_t target_y);   /* one frame */
bool thrower_take_hit(boss_thrower *t, uint8_t damage);    /* false if ignored */
bool thrower_swipe_live(const boss_thrower *t);
bool thrower_ice_live(const boss_thrower *t);   /* FALLING or FLYING */
void thrower_ice_struck(boss_thrower *t);       /* it hit a turtle: ICE_NONE; in CATCH also to IDLE */

#endif /* TMNT_BOSS_THROWER_H */
