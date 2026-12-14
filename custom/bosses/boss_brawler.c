#include "boss_brawler.h"
#include "boss_common.h"

static void set_mode(boss_brawler *b, uint8_t mode)
{
    b->mode = mode;
    b->timer = 0;
}

static fx_t distance(fx_t a, fx_t b)
{
    return a > b ? a - b : b - a;
}

static bool in_reach(const boss_brawler *b, fx_t target_x, fx_t target_y)
{
    return distance(target_x, b->pos_x) <= BRAWLER_REACH_X && distance(target_y, b->pos_y) <= BRAWLER_REACH_Y;
}

static void face(boss_brawler *b, fx_t target_x)
{
    if (target_x != b->pos_x)
        b->facing = target_x > b->pos_x ? 1 : -1;
}

/* One step in depth toward the target, never past it, inside the arena */
static void step_depth(boss_brawler *b, fx_t target_y, fx_t speed)
{
    const fx_t left = distance(target_y, b->pos_y);
    const fx_t step = left < speed ? left : speed;

    b->pos_y = fx_clamp(target_y > b->pos_y ? b->pos_y + step : b->pos_y - step, b->min_y, b->max_y);
}

static void end_charge(boss_brawler *b)
{
    set_mode(b, BRAWLER_IDLE);
    b->charge_wait = BRAWLER_CHARGE_WAIT;
}

/* Standing while he gets ready, then across to the wall, drifting toward the target's row */
static void charge(boss_brawler *b, fx_t target_x, fx_t target_y)
{
    if (b->timer == 1)
        face(b, target_x);
    if (b->timer <= BRAWLER_CHARGE_WINDUP)
        return;
    b->pos_x = fx_clamp(b->pos_x + b->facing * BRAWLER_CHARGE_SPEED, b->min_x, b->max_x);
    if (distance(target_y, b->pos_y) >= BRAWLER_DRIFT_FROM)
        step_depth(b, target_y, BRAWLER_CHARGE_DRIFT);
    if (b->pos_x == b->min_x || b->pos_x == b->max_x)
        end_charge(b);
}

void brawler_init(boss_brawler *b, fx_t x, fx_t y)
{
    b->pos_x = x;
    b->pos_y = y;
    b->min_x = b->min_y = INT32_MIN;
    b->max_x = b->max_y = INT32_MAX;
    b->timer = 0;
    b->strike_wait = 0;
    b->charge_wait = BRAWLER_CHARGE_WAIT;
    b->mode = BRAWLER_IDLE;
    b->health = BRAWLER_MAX_HEALTH;
    b->hits_taken = 0;
    b->strike_back = 0;
    b->facing = -1;
}

void brawler_set_arena(boss_brawler *b, fx_t min_x, fx_t max_x, fx_t min_y, fx_t max_y)
{
    b->min_x = min_x;
    b->max_x = max_x;
    b->min_y = min_y;
    b->max_y = max_y;
}

void brawler_update(boss_brawler *b, fx_t target_x, fx_t target_y)
{
    b->timer++;
    if (b->strike_wait > 0)
        b->strike_wait--;
    if (b->charge_wait > 0)
        b->charge_wait--;

    switch (b->mode) {
    case BRAWLER_IDLE:
        face(b, target_x);
        if (in_reach(b, target_x, target_y) && b->strike_wait == 0)
            set_mode(b, BRAWLER_STRIKE);
        else if (b->timer >= BRAWLER_IDLE_FRAMES)
            set_mode(b, BRAWLER_WALK);
        break;

    case BRAWLER_WALK:
        if (in_reach(b, target_x, target_y)) {
            if (b->strike_wait == 0)
                set_mode(b, BRAWLER_STRIKE);
        } else if (b->charge_wait == 0 && distance(target_y, b->pos_y) <= BRAWLER_REACH_Y) {
            /* on the row and out of reach, so further than REACH_X off */
            set_mode(b, BRAWLER_CHARGE);
        } else {
            boss_walk_toward(&b->pos_x, &b->facing, target_x, BRAWLER_WALK_X, b->min_x, b->max_x);
            step_depth(b, target_y, BRAWLER_WALK_Y);
        }
        break;

    case BRAWLER_STRIKE:
        if (b->timer == 1)
            face(b, target_x);
        if (b->timer >= BRAWLER_STRIKE_FRAMES) {
            set_mode(b, BRAWLER_IDLE);
            b->strike_wait = BRAWLER_STRIKE_WAIT;
            b->strike_back = 0;
        }
        break;

    case BRAWLER_CHARGE:
        charge(b, target_x, target_y);
        break;

    case BRAWLER_HURT:
        if (b->timer >= BRAWLER_HURT_FRAMES)
            set_mode(b, b->strike_back ? BRAWLER_STRIKE : BRAWLER_IDLE);
        break;

    case BRAWLER_DEFEATED:
        break;
    }
}

bool brawler_take_hit(boss_brawler *b, uint8_t damage)
{
    if (b->mode == BRAWLER_HURT || b->mode == BRAWLER_DEFEATED || b->mode == BRAWLER_CHARGE
        || (b->mode == BRAWLER_STRIKE && b->strike_back))
        return false;

    b->health = boss_hit_points_after(b->health, damage);
    if (++b->hits_taken >= BRAWLER_HITS_BACK) {
        b->strike_back = 1;
        b->hits_taken = 0;
    }
    set_mode(b, b->health == 0 ? BRAWLER_DEFEATED : BRAWLER_HURT);
    return true;
}

bool brawler_strike_live(const boss_brawler *b)
{
    return b->mode == BRAWLER_STRIKE && b->timer >= BRAWLER_STRIKE_FROM && b->timer < BRAWLER_STRIKE_UNTIL;
}

bool brawler_charge_live(const boss_brawler *b)
{
    return b->mode == BRAWLER_CHARGE && b->timer > BRAWLER_CHARGE_WINDUP;
}
