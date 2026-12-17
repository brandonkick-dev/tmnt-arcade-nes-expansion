#include "boss_thrower.h"
#include "boss_common.h"

static void set_mode(boss_thrower *t, uint8_t mode)
{
    t->mode = mode;
    t->timer = 0;
}

static fx_t distance(fx_t a, fx_t b)
{
    return a > b ? a - b : b - a;
}

static bool in_reach(const boss_thrower *t, fx_t target_x, fx_t target_y)
{
    return distance(target_x, t->pos_x) <= THROWER_REACH_X && distance(target_y, t->pos_y) <= THROWER_REACH_Y;
}

static void face(boss_thrower *t, fx_t target_x)
{
    if (target_x != t->pos_x)
        t->facing = target_x > t->pos_x ? 1 : -1;
}

/* One step in depth toward the target, never past it, inside the arena */
static void step_depth(boss_thrower *t, fx_t target_y)
{
    const fx_t left = distance(target_y, t->pos_y);
    const fx_t step = left < THROWER_WALK_Y ? left : THROWER_WALK_Y;

    t->pos_y = fx_clamp(target_y > t->pos_y ? t->pos_y + step : t->pos_y - step, t->min_y, t->max_y);
}

static void drop_ice(boss_thrower *t)
{
    t->ice = ICE_FALLING;
    t->ice_x = t->pos_x;
    t->ice_y = t->pos_y;
    t->ice_height = ICE_DROP_HEIGHT;
    t->ice_vel_x = 0;
    t->ball_wait = THROWER_BALL_EVERY;
}

/* A thrown ball flies on until it is past the arena. (The margin is added to the ball, not to the arena's ends,
   which may be the limits of fx_t) */
static void fly_ice(boss_thrower *t)
{
    if (t->ice != ICE_FLYING)
        return;
    t->ice_x += t->ice_vel_x;
    if (t->ice_x + ICE_MARGIN < t->min_x || t->ice_x - ICE_MARGIN > t->max_x)
        t->ice = ICE_NONE;
}

void thrower_init(boss_thrower *t, fx_t x, fx_t y)
{
    t->pos_x = x;
    t->pos_y = y;
    t->min_x = t->min_y = INT32_MIN;
    t->max_x = t->max_y = INT32_MAX;
    t->enter_y = y;
    t->timer = 0;
    t->swipe_wait = 0;
    t->ball_wait = THROWER_BALL_EVERY;
    t->mode = THROWER_IDLE;
    t->health = THROWER_MAX_HEALTH;
    t->hits_taken = 0;
    t->strike_back = 0;
    t->facing = -1;
    t->ice_x = t->ice_y = t->ice_height = t->ice_vel_x = 0;
    t->ice = ICE_NONE;
}

void thrower_set_arena(boss_thrower *t, fx_t min_x, fx_t max_x, fx_t min_y, fx_t max_y)
{
    t->min_x = min_x;
    t->max_x = max_x;
    t->min_y = min_y;
    t->max_y = max_y;
}

void thrower_enter(boss_thrower *t, fx_t to_y)
{
    t->enter_y = to_y;
    set_mode(t, THROWER_ENTER);
}

void thrower_update(boss_thrower *t, fx_t target_x, fx_t target_y)
{
    t->timer++;
    if (t->mode == THROWER_ENTER) {
        if (t->timer > THROWER_ENTER_WAIT)
            step_depth(t, t->enter_y);
        if (t->pos_y == t->enter_y)
            set_mode(t, THROWER_IDLE);
        return;
    }
    if (t->swipe_wait > 0)
        t->swipe_wait--;
    if (t->ball_wait > 0)
        t->ball_wait--;
    fly_ice(t);

    /* a ball that is due comes before a swipe or a step */
    if ((t->mode == THROWER_IDLE || t->mode == THROWER_WALK) && t->ball_wait == 0 && t->ice == ICE_NONE) {
        set_mode(t, THROWER_CATCH);
        drop_ice(t);
        return;
    }

    switch (t->mode) {
    case THROWER_IDLE:
        face(t, target_x);
        if (in_reach(t, target_x, target_y) && t->swipe_wait == 0)
            set_mode(t, THROWER_SWIPE);
        else if (t->timer >= THROWER_IDLE_FRAMES)
            set_mode(t, THROWER_WALK);
        break;

    case THROWER_WALK:
        if (in_reach(t, target_x, target_y)) {
            if (t->swipe_wait == 0)
                set_mode(t, THROWER_SWIPE);
        } else {
            boss_walk_toward(&t->pos_x, &t->facing, target_x, THROWER_WALK_X, t->min_x, t->max_x);
            step_depth(t, target_y);
        }
        /* with a ball still flying he walks on until it is gone */
        if (t->mode == THROWER_WALK && t->timer >= THROWER_WALK_FRAMES && t->ice == ICE_NONE) {
            set_mode(t, THROWER_CATCH);
            drop_ice(t);
        }
        break;

    case THROWER_SWIPE:
        if (t->timer == 1)
            face(t, target_x);
        if (t->timer >= THROWER_SWIPE_FRAMES) {
            set_mode(t, THROWER_IDLE);
            t->swipe_wait = THROWER_SWIPE_WAIT;
            t->strike_back = 0;
        }
        break;

    case THROWER_CATCH:
        t->ice_height -= ICE_FALL_SPEED;
        if (t->ice_height <= ICE_CATCH_HEIGHT) {
            t->ice_height = ICE_CATCH_HEIGHT;
            t->ice = ICE_HELD;
            face(t, target_x);
            set_mode(t, THROWER_THROW);
        }
        break;

    case THROWER_THROW:
        if (t->timer == ICE_RELEASE_FRAME && t->ice == ICE_HELD) {
            t->ice = ICE_FLYING;
            t->ice_height = ICE_FLY_HEIGHT;
            t->ice_vel_x = t->facing * ICE_SPEED;
        }
        if (t->timer >= THROWER_THROW_FRAMES)
            set_mode(t, THROWER_IDLE);
        break;

    case THROWER_HURT:
        if (t->timer >= THROWER_HURT_FRAMES)
            set_mode(t, t->strike_back ? THROWER_SWIPE : THROWER_IDLE);
        break;

    case THROWER_DEFEATED:
    case THROWER_ENTER:    /* (above) */
        break;
    }
}

bool thrower_take_hit(boss_thrower *t, uint8_t damage)
{
    if (t->mode == THROWER_ENTER || t->mode == THROWER_HURT || t->mode == THROWER_DEFEATED || t->mode == THROWER_THROW
        || (t->mode == THROWER_SWIPE && t->strike_back))
        return false;

    t->health = boss_hit_points_after(t->health, damage);
    if (++t->hits_taken >= THROWER_HITS_BACK) {
        t->strike_back = 1;
        t->hits_taken = 0;
    }
    if (t->mode == THROWER_CATCH || t->health == 0)    /* the ball he was catching is lost; at the end, any ball */
        t->ice = ICE_NONE;
    set_mode(t, t->health == 0 ? THROWER_DEFEATED : THROWER_HURT);
    return true;
}

bool thrower_swipe_live(const boss_thrower *t)
{
    return t->mode == THROWER_SWIPE && t->timer >= THROWER_SWIPE_FROM && t->timer < THROWER_SWIPE_UNTIL;
}

bool thrower_ice_live(const boss_thrower *t)
{
    return t->ice == ICE_FALLING || t->ice == ICE_FLYING;
}

void thrower_ice_struck(boss_thrower *t)
{
    t->ice = ICE_NONE;
    if (t->mode == THROWER_CATCH)
        set_mode(t, THROWER_IDLE);
}
