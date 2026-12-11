#ifndef TMNT_BOSS_SHOGUN_H
#define TMNT_BOSS_SHOGUN_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "entities/fixed.h"

typedef enum { SHOGUN_IDLE, SHOGUN_PATROL_WALK, SHOGUN_CHARGE, SHOGUN_SLASH,
               SHOGUN_HURT, SHOGUN_DEFEATED } shogun_mode;

#define SHOGUN_MAX_HIT_POINTS     56
#define SHOGUN_IDLE_FRAMES    45
#define SHOGUN_PATROL_FRAMES  90
#define SHOGUN_HURT_FRAMES    30

#define SHOGUN_WALK_SPEED     0x140
#define SHOGUN_CHARGE_SPEED   0x500
#define SHOGUN_CHARGE_WINDUP_FRAMES 20
#define SHOGUN_CHARGE_FRAMES 60
#define SHOGUN_SLASH_FRAMES   40
#define SHOGUN_SLASH_LIVE_FROM    14
#define SHOGUN_SLASH_LIVE_UNTIL   24

typedef struct {
    fx_t pos_x, pos_y, vel_x;
    uint16_t timer;                        /* frames in the current stance */
    uint8_t stance, hit_points, attacks_done;
    int8_t facing;                         /* -1 left, +1 right */
    fx_t arena_min_x, arena_max_x;         /* pos_x stays inside these */
} boss_shogun;

void shogun_init(boss_shogun *s, fx_t x, fx_t y);          /* idle, full hit points, facing -1, arena INT32_MIN/INT32_MAX */
void shogun_update(boss_shogun *s, fx_t target_x);         /* one frame */
void shogun_set_arena(boss_shogun *s, fx_t lo, fx_t hi);   /* pos_x stays inside these */
bool shogun_take_hit(boss_shogun *s, uint8_t damage);      /* false if ignored */

/* Charge and slash hit box predicates (for glue) */
bool shogun_charge_live(const boss_shogun *s);              /* charge live since windup */
bool shogun_slash_live(const boss_shogun *s);               /* slash live in window */

#endif /* TMNT_BOSS_SHOGUN_H */
