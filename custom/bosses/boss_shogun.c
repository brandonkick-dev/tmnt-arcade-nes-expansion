#include "boss_shogun.h"

static void shogun_set_mode(boss_shogun *s, uint8_t mode) {
    s->stance = mode;
    s->timer = 0;
}

void shogun_set_arena(boss_shogun *s, fx_t lo, fx_t hi) {
    s->arena_min_x = lo;
    s->arena_max_x = hi;
}

void shogun_init(boss_shogun *s, fx_t x, fx_t y) {
    s->facing = -1;
    s->pos_x = x;
    s->pos_y = y;
    s->vel_x = 0;
    s->hit_points = SHOGUN_MAX_HIT_POINTS;
    s->attacks_done = 0;
    s->timer = 0;
    s->stance = SHOGUN_IDLE;
    s->arena_min_x = INT32_MIN;
    s->arena_max_x = INT32_MAX;
}

void shogun_update(boss_shogun *s, fx_t target_x) {
    s->timer++;

    switch (s->stance) {
    case SHOGUN_IDLE:
        if (s->timer >= SHOGUN_IDLE_FRAMES) {
            shogun_set_mode(s, SHOGUN_PATROL_WALK);
        }
        break;

    case SHOGUN_PATROL_WALK:
        /* Face the target */
        if (target_x != s->pos_x) {
            s->facing = (target_x > s->pos_x) ? 1 : -1;
        }

        /* Walk toward target, clamped to arena */
        if (s->facing == 1) {
            if (s->pos_x < target_x) {
                s->pos_x += SHOGUN_WALK_SPEED;
                if (s->pos_x > target_x) {
                    s->pos_x = target_x;
                }
            }
        } else {
            if (s->pos_x > target_x) {
                s->pos_x -= SHOGUN_WALK_SPEED;
                if (s->pos_x < target_x) {
                    s->pos_x = target_x;
                }
            }
        }

        s->pos_x = fx_clamp(s->pos_x, s->arena_min_x, s->arena_max_x);

        /* Decide which attack: even attacks_done -> charge, odd -> slash */
        if (s->timer >= SHOGUN_PATROL_FRAMES) {
            if ((s->attacks_done & 1) == 0) {
                /* Charge */
                shogun_set_mode(s, SHOGUN_CHARGE);
                s->vel_x = s->facing * SHOGUN_CHARGE_SPEED;
            } else {
                /* Slash */
                shogun_set_mode(s, SHOGUN_SLASH);
            }
        }
        break;

    case SHOGUN_CHARGE:
        /* Stand still during windup frames, then move */
        if (s->timer < SHOGUN_CHARGE_WINDUP_FRAMES) {
            /* Windup - don't move yet */
        } else {
            s->pos_x += s->vel_x;
            s->pos_x = fx_clamp(s->pos_x, s->arena_min_x, s->arena_max_x);
        }

        /* Attack live after windup */

        if (s->timer >= SHOGUN_CHARGE_FRAMES) {
            s->attacks_done++;
            shogun_set_mode(s, SHOGUN_IDLE);
        }
        break;

    case SHOGUN_SLASH:
        /* Stand still */
        if (s->timer >= SHOGUN_SLASH_FRAMES) {
            s->attacks_done++;
            shogun_set_mode(s, SHOGUN_IDLE);
        }
        break;

    case SHOGUN_HURT:
        /* Stand still, no velocity */
        if (s->timer >= SHOGUN_HURT_FRAMES) {
            shogun_set_mode(s, SHOGUN_IDLE);
        }
        break;

    case SHOGUN_DEFEATED:
        break;
    }
}

bool shogun_take_hit(boss_shogun *s, uint8_t damage) {
    /* Ignored in HURT and DEFEATED, as Tora's */
    if (s->stance == SHOGUN_DEFEATED || s->stance == SHOGUN_HURT) {
        return false;
    }

    /* Hit clears velocity (interrupts charge/slash) */
    s->vel_x = 0;

    /* Subtract damage, no underflow */
    if (s->hit_points > damage) {
        s->hit_points -= damage;
    } else {
        s->hit_points = 0;
    }

    /* Reset to ground and stop breath/projectile effects if any */

    /* Determine result: hurt or defeated */
    if (s->hit_points == 0) {
        shogun_set_mode(s, SHOGUN_DEFEATED);
    } else {
        shogun_set_mode(s, SHOGUN_HURT);
    }

    return true;
}

/* Helper predicates for glue code */
bool shogun_charge_live(const boss_shogun *s) {
    return s->stance == SHOGUN_CHARGE && s->timer >= SHOGUN_CHARGE_WINDUP_FRAMES;
}

bool shogun_slash_live(const boss_shogun *s) {
    return s->stance == SHOGUN_SLASH && s->timer >= SHOGUN_SLASH_LIVE_FROM && s->timer < SHOGUN_SLASH_LIVE_UNTIL;
}
