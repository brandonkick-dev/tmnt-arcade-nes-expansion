#include <stdio.h>
#include "bosses/boss_thrower.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

#define HOME_X  FX(200)
#define HOME_Y  FX(50)
#define FAR_X   FX(400)     /* out of reach */

static boss_thrower at_home(void)
{
    boss_thrower t;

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
    run(&t, THROWER_WALK_FRAMES, HOME_X + FX(1000), HOME_Y);
    CHECK(t.mode == THROWER_IDLE && t.timer == 0);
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

int main(void)
{
    CHECK(test_init() == 0);
    CHECK(test_idle_then_walk() == 0);
    CHECK(test_walk_both_axes() == 0);
    CHECK(test_swipe_in_reach() == 0);
    CHECK(test_swipe_window() == 0);
    CHECK(test_swipe_wait() == 0);
    CHECK(test_hurt_ignores_hit() == 0);
    CHECK(test_strikes_back_after_three() == 0);
    CHECK(test_defeated() == 0);
    return 0;
}
