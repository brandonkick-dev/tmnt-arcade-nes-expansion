#include <stdio.h>
#include <string.h>
#include "bosses/boss_thrower.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

#define HOME_X  FX(200)
#define HOME_Y  FX(50)
#define FAR_X   FX(400)     /* out of reach */

static boss_thrower at_home(void)
{
    boss_thrower t;

    memset(&t, 0xAA, sizeof(t));    /* (so that init has to set every field) */
    thrower_init(&t, HOME_X, HOME_Y);
    return t;
}

static void run(boss_thrower *t, unsigned frames, fx_t x, fx_t y)
{
    while (frames-- > 0)
        thrower_update(t, x, y);
}

static int test_init(void)
{
    const boss_thrower t = at_home();

    CHECK(t.pos_x == HOME_X && t.pos_y == HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.health == THROWER_MAX_HEALTH && t.facing == -1);
    CHECK(t.timer == 0 && t.swipe_wait == 0 && t.hits_taken == 0 && t.strike_back == 0);
    CHECK(t.min_x == INT32_MIN && t.min_y == INT32_MIN && t.max_x == INT32_MAX && t.max_y == INT32_MAX);
    return 0;
}

static int test_idle_then_walk(void)
{
    boss_thrower t = at_home();

    run(&t, 44, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.facing == 1 && t.pos_x == HOME_X);
    run(&t, 1, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_WALK && t.timer == 0);
    return 0;
}

/* A far target on his row: idle, a walk, and the ball starts to fall */
static boss_thrower catching(void)
{
    boss_thrower t = at_home();

    run(&t, THROWER_IDLE_FRAMES + THROWER_WALK_FRAMES, HOME_X + FX(1000), HOME_Y);
    return t;
}

static int test_catch_after_walk(void)
{
    boss_thrower t = at_home();

    run(&t, THROWER_IDLE_FRAMES + THROWER_WALK_FRAMES - 1, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_WALK && t.ice == ICE_NONE && !thrower_ice_live(&t));
    run(&t, 1, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_CATCH && t.timer == 0);
    CHECK(t.ice == ICE_FALLING && t.ice_height == ICE_DROP_HEIGHT && thrower_ice_live(&t));
    return 0;
}

static int test_ice_falls_on_him(void)
{
    boss_thrower t = catching();
    const fx_t x = t.pos_x;

    while (t.mode == THROWER_CATCH) {
        CHECK(t.ice_x == t.pos_x && t.ice_y == t.pos_y && t.pos_x == x && t.pos_y == HOME_Y);
        run(&t, 1, HOME_X - FX(300), HOME_Y + FX(30));    /* (the target moves; he does not) */
    }
    CHECK(t.ice_x == x && t.ice_y == HOME_Y);
    return 0;
}

static int test_catch_then_throw(void)
{
    boss_thrower t = catching();

    for (unsigned frame = 1; frame < 28; frame++) {
        run(&t, 1, HOME_X + FX(1000), HOME_Y);
        CHECK(t.mode == THROWER_CATCH && t.ice == ICE_FALLING);
        CHECK(t.ice_height == ICE_DROP_HEIGHT - (fx_t)(frame * ICE_FALL_SPEED));
    }
    run(&t, 1, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_THROW && t.timer == 0);
    CHECK(t.ice == ICE_HELD && t.ice_height == ICE_CATCH_HEIGHT && !thrower_ice_live(&t));
    return 0;
}

static int test_release(void)
{
    static const fx_t targets[] = { HOME_X - FX(300), HOME_X + FX(1000) };

    for (unsigned i = 0; i < 2; i++) {
        boss_thrower t = catching();
        const int way = targets[i] > t.pos_x ? 1 : -1;
        const fx_t x = t.pos_x;

        run(&t, 28, targets[i], HOME_Y);
        CHECK(t.mode == THROWER_THROW && t.facing == way);
        run(&t, ICE_RELEASE_FRAME - 1, targets[i], HOME_Y);
        CHECK(t.ice == ICE_HELD);
        run(&t, 1, targets[i], HOME_Y);
        CHECK(t.ice == ICE_FLYING && t.ice_x == x && t.ice_height == ICE_FLY_HEIGHT && thrower_ice_live(&t));
        run(&t, 1, targets[i], HOME_Y);
        CHECK(t.ice_x == x + way * ICE_SPEED && t.ice_y == HOME_Y);
        run(&t, THROWER_THROW_FRAMES - ICE_RELEASE_FRAME - 2, targets[i], HOME_Y);
        CHECK(t.mode == THROWER_THROW);
        run(&t, 1, targets[i], HOME_Y);
        CHECK(t.mode == THROWER_IDLE && t.ice == ICE_FLYING);
    }
    return 0;
}

static int test_no_hit_while_throwing(void)
{
    boss_thrower t = catching();

    run(&t, 28, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_THROW);
    CHECK(!thrower_take_hit(&t, 2));
    CHECK(t.health == THROWER_MAX_HEALTH && t.mode == THROWER_THROW && t.ice == ICE_HELD);
    return 0;
}

static int test_hit_while_catching_loses_ice(void)
{
    boss_thrower t = catching();

    CHECK(thrower_take_hit(&t, 2));
    CHECK(t.mode == THROWER_HURT && t.ice == ICE_NONE && t.health == THROWER_MAX_HEALTH - 2);
    return 0;
}

/* A ball in flight to the right, and him idle again */
static boss_thrower thrown(void)
{
    boss_thrower t = catching();

    run(&t, 28 + THROWER_THROW_FRAMES, HOME_X + FX(1000), HOME_Y);
    return t;
}

static int test_ice_leaves_arena(void)
{
    for (int way = -1; way <= 1; way += 2) {
        boss_thrower t = at_home();
        const fx_t edge = HOME_X + way * (FX(100) + ICE_MARGIN);

        thrower_set_arena(&t, HOME_X - FX(100), HOME_X + FX(100), FX(0), FX(100));
        t.ice = ICE_FLYING;
        t.ice_x = edge - way * ICE_SPEED;
        t.ice_vel_x = way * ICE_SPEED;
        run(&t, 1, HOME_X + FX(60), HOME_Y);
        CHECK(t.ice == ICE_FLYING && t.ice_x == edge);    /* at the margin's end it is still there */
        run(&t, 1, HOME_X + FX(60), HOME_Y);
        CHECK(t.ice == ICE_NONE && !thrower_ice_live(&t));
    }
    return 0;
}

static int test_ice_struck(void)
{
    boss_thrower t = catching();

    run(&t, 5, HOME_X + FX(1000), HOME_Y);
    thrower_ice_struck(&t);                      /* falling: he is left with nothing to catch */
    CHECK(t.ice == ICE_NONE && t.mode == THROWER_IDLE && t.timer == 0);

    t = thrown();
    CHECK(t.mode == THROWER_IDLE && t.ice == ICE_FLYING);
    run(&t, 3, HOME_X + FX(1000), HOME_Y);
    thrower_ice_struck(&t);                      /* flying: only the ball is gone */
    CHECK(t.ice == ICE_NONE && t.mode == THROWER_IDLE && t.timer == 3);

    t = thrown();                                /* and no ball outlives him */
    CHECK(thrower_take_hit(&t, THROWER_MAX_HEALTH));
    CHECK(t.mode == THROWER_DEFEATED && t.ice == ICE_NONE);
    return 0;
}

static int test_no_second_ball_while_flying(void)
{
    boss_thrower t = at_home();

    t.ice = ICE_FLYING;                          /* (held still, so that it stays) */
    run(&t, THROWER_IDLE_FRAMES + THROWER_WALK_FRAMES + 50, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_WALK && t.ice == ICE_FLYING);
    thrower_ice_struck(&t);
    run(&t, 1, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_CATCH && t.ice == ICE_FALLING);
    return 0;
}

static int test_walk_both_axes(void)
{
    boss_thrower t = at_home();

    run(&t, THROWER_IDLE_FRAMES, FAR_X, FX(80));
    run(&t, 1, FAR_X, FX(80));
    CHECK(t.pos_x == HOME_X + THROWER_WALK_X && t.pos_y == HOME_Y + THROWER_WALK_Y);

    /* a step in depth stops on the target, not past it */
    run(&t, 1, FAR_X, t.pos_y - 0x20);
    CHECK(t.pos_y == HOME_Y + THROWER_WALK_Y - 0x20);

    /* and inside the arena */
    thrower_set_arena(&t, FX(0), FX(500), FX(40), t.pos_y);
    run(&t, 10, FAR_X, FX(80));
    CHECK(t.pos_y == HOME_Y + THROWER_WALK_Y - 0x20);

    thrower_set_arena(&t, FX(0), FX(500), t.pos_y, FX(90));
    run(&t, 10, FAR_X, FX(20));
    CHECK(t.pos_y == HOME_Y + THROWER_WALK_Y - 0x20);
    return 0;
}

static int test_swipe_in_reach(void)
{
    static const struct { fx_t dx, dy; bool swipes; } cases[] = {
        { FX(50), FX(8), true }, { -FX(50), -FX(8), true }, { FX(51), 0, false }, { 0, FX(9), false },
    };

    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        boss_thrower t = at_home();

        run(&t, 1, HOME_X + cases[i].dx, HOME_Y + cases[i].dy);
        CHECK((t.mode == THROWER_SWIPE) == cases[i].swipes);
    }
    return 0;
}

static int test_swipe_window(void)
{
    boss_thrower t = at_home();

    run(&t, 1, HOME_X + FX(10), HOME_Y);
    CHECK(t.mode == THROWER_SWIPE && t.timer == 0);
    for (unsigned frame = 1; frame < THROWER_SWIPE_FRAMES; frame++) {
        run(&t, 1, HOME_X + FX(10), HOME_Y);
        CHECK(t.timer == frame);
        CHECK(thrower_swipe_live(&t) == (frame >= 10 && frame < 20));
    }
    CHECK(t.facing == 1);
    return 0;
}

static int test_swipe_wait(void)
{
    boss_thrower t = at_home();

    run(&t, 1 + THROWER_SWIPE_FRAMES, HOME_X, HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.swipe_wait == THROWER_SWIPE_WAIT);
    for (unsigned frame = 1; frame < THROWER_SWIPE_WAIT; frame++) {
        run(&t, 1, HOME_X, HOME_Y);
        CHECK(t.mode != THROWER_SWIPE);
    }
    run(&t, 1, HOME_X, HOME_Y);
    CHECK(t.mode == THROWER_SWIPE);
    return 0;
}

static int test_hurt_ignores_hit(void)
{
    boss_thrower t = at_home();

    CHECK(thrower_take_hit(&t, 2));
    CHECK(t.mode == THROWER_HURT && t.health == THROWER_MAX_HEALTH - 2);
    CHECK(!thrower_take_hit(&t, 2));
    CHECK(t.health == THROWER_MAX_HEALTH - 2 && t.hits_taken == 1);
    run(&t, THROWER_HURT_FRAMES - 1, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_HURT);
    run(&t, 1, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_IDLE);
    return 0;
}

static int test_strikes_back_after_three(void)
{
    boss_thrower t = at_home();

    for (unsigned hit = 1; hit < THROWER_HITS_BACK; hit++) {
        CHECK(thrower_take_hit(&t, 2));
        run(&t, THROWER_HURT_FRAMES, FAR_X, HOME_Y);
        CHECK(t.mode == THROWER_IDLE && t.strike_back == 0);
    }
    CHECK(thrower_take_hit(&t, 2));
    run(&t, THROWER_HURT_FRAMES, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_SWIPE);    /* (at once, though the target is out of reach) */
    CHECK(!thrower_take_hit(&t, 2));
    run(&t, THROWER_SWIPE_FRAMES, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.strike_back == 0 && t.hits_taken == 0);
    CHECK(thrower_take_hit(&t, 2));
    return 0;
}

static int test_defeated(void)
{
    boss_thrower t = at_home();

    CHECK(thrower_take_hit(&t, THROWER_MAX_HEALTH + 5));
    CHECK(t.mode == THROWER_DEFEATED && t.health == 0);
    CHECK(!thrower_take_hit(&t, 2));
    run(&t, 200, HOME_X, HOME_Y);
    CHECK(t.mode == THROWER_DEFEATED && t.pos_x == HOME_X && !thrower_swipe_live(&t));
    return 0;
}

static int test_walk_into_reach(void)
{
    boss_thrower t = at_home();

    run(&t, THROWER_IDLE_FRAMES + 1, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_WALK);
    run(&t, 1, t.pos_x + FX(40), HOME_Y);
    CHECK(t.mode == THROWER_SWIPE && t.timer == 0);

    t = at_home();                      /* not yet able to swipe: he stands */
    run(&t, THROWER_IDLE_FRAMES, FAR_X, HOME_Y);
    t.swipe_wait = 10;
    run(&t, 1, HOME_X + FX(40), HOME_Y);
    CHECK(t.mode == THROWER_WALK && t.pos_x == HOME_X);
    return 0;
}

/* A blow is aimed at where the target is as it starts, here one struck back to a target gone behind him */
static int test_swipe_faces_target(void)
{
    boss_thrower t = at_home();

    for (unsigned hit = 1; hit <= THROWER_HITS_BACK; hit++) {
        CHECK(thrower_take_hit(&t, 2));
        run(&t, THROWER_HURT_FRAMES, HOME_X + FX(300), HOME_Y);
    }
    CHECK(t.mode == THROWER_SWIPE && t.facing == -1);
    run(&t, 1, HOME_X + FX(300), HOME_Y);
    CHECK(t.facing == 1);
    run(&t, 1, HOME_X - FX(300), HOME_Y);      /* and does not turn after that */
    CHECK(t.facing == 1);
    return 0;
}

static int test_hit_while_swiping(void)
{
    boss_thrower t = at_home();

    run(&t, 1, HOME_X + FX(10), HOME_Y);
    CHECK(t.mode == THROWER_SWIPE && t.strike_back == 0);
    CHECK(thrower_take_hit(&t, 2));
    CHECK(t.mode == THROWER_HURT && t.health == THROWER_MAX_HEALTH - 2 && !thrower_swipe_live(&t));
    return 0;
}

/* A target that stays in reach is only swiped at, until a ball is due */
static int test_ball_due_in_reach(void)
{
    boss_thrower t;
    int frame;

    thrower_init(&t, FX(100), FX(40));
    thrower_set_arena(&t, FX(0), FX(400), FX(0), FX(96));
    for (frame = 1; frame < THROWER_BALL_EVERY; frame++) {
        thrower_update(&t, FX(80), FX(40));
        CHECK(t.ice == ICE_NONE);
    }
    while (t.mode != THROWER_CATCH && frame < THROWER_BALL_EVERY + THROWER_SWIPE_FRAMES + 2) {
        thrower_update(&t, FX(80), FX(40));
        frame++;
    }
    CHECK(t.mode == THROWER_CATCH);
    CHECK(t.ice == ICE_FALLING && t.ice_x == t.pos_x);
    CHECK(t.ball_wait == THROWER_BALL_EVERY);
    return 0;
}

/* Out of a doorway: standing, then straight forward in depth, unhittable and doing nothing until there */
static int test_enter(void)
{
    boss_thrower t = at_home();
    const fx_t to = HOME_Y - FX(2);    /* (4 frames' walk) */

    thrower_enter(&t, to);
    CHECK(t.mode == THROWER_ENTER && t.timer == 0);
    run(&t, THROWER_ENTER_WAIT, HOME_X, HOME_Y);    /* (the target in reach: no swipe) */
    CHECK(t.mode == THROWER_ENTER && t.pos_x == HOME_X && t.pos_y == HOME_Y);
    CHECK(!thrower_take_hit(&t, 4) && t.health == THROWER_MAX_HEALTH);
    run(&t, 3, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_ENTER && t.pos_x == HOME_X && t.pos_y < HOME_Y && t.pos_y > to);
    CHECK(!thrower_take_hit(&t, 4));
    run(&t, 1, FAR_X, HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.timer == 0 && t.pos_y == to);
    CHECK(t.ball_wait == THROWER_BALL_EVERY && t.ice == ICE_NONE);
    CHECK(thrower_take_hit(&t, 4) && t.health == THROWER_MAX_HEALTH - 4);
    return 0;
}

int main(void)
{
    CHECK(test_enter() == 0);
    CHECK(test_ball_due_in_reach() == 0);
    CHECK(test_init() == 0);
    CHECK(test_idle_then_walk() == 0);
    CHECK(test_walk_both_axes() == 0);
    CHECK(test_swipe_in_reach() == 0);
    CHECK(test_swipe_window() == 0);
    CHECK(test_swipe_wait() == 0);
    CHECK(test_hurt_ignores_hit() == 0);
    CHECK(test_strikes_back_after_three() == 0);
    CHECK(test_defeated() == 0);
    CHECK(test_walk_into_reach() == 0);
    CHECK(test_swipe_faces_target() == 0);
    CHECK(test_hit_while_swiping() == 0);
    CHECK(test_catch_after_walk() == 0);
    CHECK(test_ice_falls_on_him() == 0);
    CHECK(test_catch_then_throw() == 0);
    CHECK(test_release() == 0);
    CHECK(test_no_hit_while_throwing() == 0);
    CHECK(test_hit_while_catching_loses_ice() == 0);
    CHECK(test_ice_leaves_arena() == 0);
    CHECK(test_ice_struck() == 0);
    CHECK(test_no_second_ball_while_flying() == 0);
    return 0;
}
