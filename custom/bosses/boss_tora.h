#ifndef TMNT_BOSS_TORA_H
#define TMNT_BOSS_TORA_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "entities/fixed.h"

typedef enum { TORA_IDLE, TORA_PATROL_WALK, TORA_LEAP_ATTACK, TORA_ICE_BREATH_PROJ,
               TORA_HURT, TORA_DEFEATED } tora_mode;

#define TORA_MAX_HEALTH     48
#define TORA_IDLE_FRAMES    60
#define TORA_PATROL_FRAMES  120
#define TORA_HURT_FRAMES    30
#define TORA_WALK_SPEED     0x100

#define TORA_LEAP_VELOCITY 0x600
#define TORA_GRAVITY 0x40
#define TORA_BREATH_SPAWN_FRAME 20
#define TORA_BREATH_FRAMES 60
#define TORA_BREATH_SPEED 0x400

typedef struct {
    fx_t pos_x, pos_y, pos_height;
    fx_t vel_x, vel_height;
    fx_t breath_x, breath_vel_x;
    uint16_t timer;              /* frames spent in the current mode */
    uint8_t mode, health, attacks_done, breath_live;
    int8_t facing;               /* -1 left, +1 right */
    fx_t arena_min_x, arena_max_x;   /* pos_x stays inside these */
} boss_tora;

void tora_init(boss_tora *t, fx_t x, fx_t y);          /* IDLE, full health, facing -1, rest zero */
void tora_update(boss_tora *t, fx_t target_x);         /* one frame */
void tora_set_arena(boss_tora *t, fx_t lo, fx_t hi);
bool tora_take_hit(boss_tora *t, uint8_t damage);      /* false if ignored */

#endif /* TMNT_BOSS_TORA_H */
