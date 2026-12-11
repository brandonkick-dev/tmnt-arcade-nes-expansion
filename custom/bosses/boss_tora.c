#include "boss_tora.h"

static void tora_set_mode(boss_tora *t, uint8_t mode) {
    t->mode = mode;
    t->timer = 0;
}

void tora_set_arena(boss_tora *t, fx_t lo, fx_t hi) {
    t->arena_min_x = lo;
    t->arena_max_x = hi;
}

void tora_init(boss_tora *t, fx_t x, fx_t y) {
    t->facing = -1;
    t->pos_x = x;
    t->pos_y = y;
    t->pos_height = 0;
    t->vel_x = 0;
    t->vel_height = 0;
    t->breath_x = 0;
    t->breath_vel_x = 0;
    t->timer = 0;
    t->mode = TORA_IDLE;
    t->health = TORA_MAX_HEALTH;
    t->attacks_done = 0;
    t->breath_live = 0;
    t->arena_min_x = INT32_MIN;
    t->arena_max_x = INT32_MAX;
}

void tora_update(boss_tora *t, fx_t target_x) {
    t->timer++;

    switch (t->mode) {
    case TORA_IDLE:
        if (t->timer >= TORA_IDLE_FRAMES) {
            tora_set_mode(t, TORA_PATROL_WALK);
        }
        break;

    case TORA_PATROL_WALK:
        if (target_x != t->pos_x) {
            t->facing = (target_x > t->pos_x) ? 1 : -1;
        }
        if (t->facing == 1) {
            if (t->pos_x < target_x) {
                t->pos_x += TORA_WALK_SPEED;
                if (t->pos_x > target_x) {
                    t->pos_x = target_x;
                }
            }
        } else {
            if (t->pos_x > target_x) {
                t->pos_x -= TORA_WALK_SPEED;
                if (t->pos_x < target_x) {
                    t->pos_x = target_x;
                }
            }
        }
        t->pos_x = fx_clamp(t->pos_x, t->arena_min_x, t->arena_max_x);
        if (t->timer >= TORA_PATROL_FRAMES) {
            if ((t->attacks_done & 1) == 0) {
                /* Even attacks_done -> leap attack */
                t->mode = TORA_LEAP_ATTACK;
                t->timer = 0;
                t->vel_height = TORA_LEAP_VELOCITY;
                t->vel_x = (target_x > t->pos_x ? 1 : -1)
                           * ((target_x > t->pos_x
                               ? target_x - t->pos_x
                               : t->pos_x - target_x)
                              / 48);
                t->pos_height = 0;
            } else {
                /* Odd attacks_done -> ice breath */
                t->mode = TORA_ICE_BREATH_PROJ;
                t->timer = 0;
                t->breath_live = 0;
            }
        }
        break;

    case TORA_LEAP_ATTACK:
        t->pos_x += t->vel_x;
        t->pos_x = fx_clamp(t->pos_x, t->arena_min_x, t->arena_max_x);
        t->pos_height += t->vel_height;
        t->vel_height -= TORA_GRAVITY;
        if (t->pos_height <= 0) {
            t->pos_height = 0;
            t->attacks_done++;
            tora_set_mode(t, TORA_IDLE);
        }
        break;

    case TORA_ICE_BREATH_PROJ:
        if (t->breath_live) {
            t->breath_x += t->breath_vel_x;
        }
        if (t->timer == TORA_BREATH_SPAWN_FRAME) {
            t->breath_live = 1;
            t->breath_x = t->pos_x;
            t->breath_vel_x = t->facing * TORA_BREATH_SPEED;
        }
        if (t->timer >= TORA_BREATH_FRAMES) {
            t->breath_live = 0;
            t->attacks_done++;
            tora_set_mode(t, TORA_IDLE);
        }
        break;

    case TORA_HURT:
        if (t->timer >= TORA_HURT_FRAMES) {
            tora_set_mode(t, TORA_IDLE);
        }
        break;

    case TORA_DEFEATED:
        break;
    }
}

bool tora_take_hit(boss_tora *t, uint8_t damage) {
    if (t->mode == TORA_HURT || t->mode == TORA_DEFEATED) {
        return false;
    }

    if (t->health > damage) {
        t->health -= damage;
    } else {
        t->health = 0;
    }

    t->pos_height = 0;
    t->breath_live = 0;

    if (t->health == 0) {
        tora_set_mode(t, TORA_DEFEATED);
    } else {
        tora_set_mode(t, TORA_HURT);
    }

    return true;
}
