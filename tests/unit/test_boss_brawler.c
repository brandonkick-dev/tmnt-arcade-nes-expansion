#include <stdio.h>
#include "bosses/boss_brawler.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

#define HOME_X  FX(200)
#define HOME_Y  FX(50)
#define FAR_X   FX(400)     /* out of reach */

static boss_brawler at_home(void)
{
    boss_brawler b;

    brawler_init(&b, HOME_X, HOME_Y);
    return b;
}

static void run(boss_brawler *b, unsigned frames, fx_t x, fx_t y)
{
    while (frames-- > 0)
        brawler_update(b, x, y);
}

static int test_init(void)
{
    const boss_brawler b = at_home();

    CHECK(b.pos_x == HOME_X && b.pos_y == HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE && b.health == BRAWLER_MAX_HEALTH && b.facing == -1);
    CHECK(b.timer == 0 && b.strike_wait == 0 && b.hits_taken == 0 && b.strike_back == 0);
    CHECK(b.min_x == INT32_MIN && b.min_y == INT32_MIN && b.max_x == INT32_MAX && b.max_y == INT32_MAX);
    return 0;
}

static int test_idle_then_walk(void)
{
    boss_brawler b = at_home();

    run(&b, 44, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE && b.facing == 1 && b.pos_x == HOME_X);
    run(&b, 1, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_WALK && b.timer == 0);
    return 0;
}

static int test_keeps_walking(void)
{
    boss_brawler b = at_home();

    run(&b, BRAWLER_IDLE_FRAMES + 1000, HOME_X + FX(5000), HOME_Y);
    CHECK(b.mode == BRAWLER_WALK && b.pos_x == HOME_X + 1000 * BRAWLER_WALK_X);
    return 0;
}

static int test_walk_both_axes(void)
{
    boss_brawler b = at_home();

    run(&b, BRAWLER_IDLE_FRAMES, FAR_X, FX(80));
    run(&b, 1, FAR_X, FX(80));
    CHECK(b.pos_x == HOME_X + BRAWLER_WALK_X && b.pos_y == HOME_Y + BRAWLER_WALK_Y);

    /* a step in depth stops on the target, not past it */
    run(&b, 1, FAR_X, b.pos_y - 0x20);
    CHECK(b.pos_y == HOME_Y + BRAWLER_WALK_Y - 0x20);

    /* and inside the arena */
    brawler_set_arena(&b, FX(0), FX(500), FX(40), b.pos_y);
    run(&b, 10, FAR_X, FX(80));
    CHECK(b.pos_y == HOME_Y + BRAWLER_WALK_Y - 0x20);
    return 0;
}

static int test_strike_in_reach(void)
{
    static const struct { fx_t dx, dy; bool strikes; } cases[] = {
        { FX(50), FX(8), true }, { -FX(50), -FX(8), true }, { FX(51), 0, false }, { 0, FX(9), false },
    };

    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        boss_brawler b = at_home();

        run(&b, 1, HOME_X + cases[i].dx, HOME_Y + cases[i].dy);
        CHECK((b.mode == BRAWLER_STRIKE) == cases[i].strikes);
    }
    return 0;
}

static int test_strike_window(void)
{
    boss_brawler b = at_home();

    run(&b, 1, HOME_X + FX(10), HOME_Y);
    CHECK(b.mode == BRAWLER_STRIKE && b.timer == 0);
    for (unsigned frame = 1; frame < BRAWLER_STRIKE_FRAMES; frame++) {
        run(&b, 1, HOME_X + FX(10), HOME_Y);
        CHECK(b.timer == frame);
        CHECK(brawler_strike_live(&b) == (frame >= 10 && frame < 20));
    }
    CHECK(b.facing == 1);
    return 0;
}

static int test_strike_wait(void)
{
    boss_brawler b = at_home();

    run(&b, 1 + BRAWLER_STRIKE_FRAMES, HOME_X, HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE && b.strike_wait == BRAWLER_STRIKE_WAIT);
    for (unsigned frame = 1; frame < BRAWLER_STRIKE_WAIT; frame++) {
        run(&b, 1, HOME_X, HOME_Y);
        CHECK(b.mode != BRAWLER_STRIKE);
    }
    run(&b, 1, HOME_X, HOME_Y);
    CHECK(b.mode == BRAWLER_STRIKE);
    return 0;
}

static int test_hurt_ignores_hit(void)
{
    boss_brawler b = at_home();

    CHECK(brawler_take_hit(&b, 2));
    CHECK(b.mode == BRAWLER_HURT && b.health == BRAWLER_MAX_HEALTH - 2);
    CHECK(!brawler_take_hit(&b, 2));
    CHECK(b.health == BRAWLER_MAX_HEALTH - 2 && b.hits_taken == 1);
    run(&b, BRAWLER_HURT_FRAMES - 1, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_HURT);
    run(&b, 1, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE);
    return 0;
}

static int test_strikes_back_after_three(void)
{
    boss_brawler b = at_home();

    for (unsigned hit = 1; hit < BRAWLER_HITS_BACK; hit++) {
        CHECK(brawler_take_hit(&b, 2));
        run(&b, BRAWLER_HURT_FRAMES, FAR_X, HOME_Y);
        CHECK(b.mode == BRAWLER_IDLE && b.strike_back == 0);
    }
    CHECK(brawler_take_hit(&b, 2));
    run(&b, BRAWLER_HURT_FRAMES, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_STRIKE);    /* (at once, though the target is out of reach) */
    CHECK(!brawler_take_hit(&b, 2));
    run(&b, BRAWLER_STRIKE_FRAMES, FAR_X, HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE && b.strike_back == 0 && b.hits_taken == 0);
    CHECK(brawler_take_hit(&b, 2));
    return 0;
}

static int test_defeated(void)
{
    boss_brawler b = at_home();

    CHECK(brawler_take_hit(&b, BRAWLER_MAX_HEALTH + 5));
    CHECK(b.mode == BRAWLER_DEFEATED && b.health == 0);
    CHECK(!brawler_take_hit(&b, 2));
    run(&b, 200, HOME_X, HOME_Y);
    CHECK(b.mode == BRAWLER_DEFEATED && b.pos_x == HOME_X && !brawler_strike_live(&b));
    return 0;
}

int main(void)
{
    CHECK(test_init() == 0);
    CHECK(test_idle_then_walk() == 0);
    CHECK(test_keeps_walking() == 0);
    CHECK(test_walk_both_axes() == 0);
    CHECK(test_strike_in_reach() == 0);
    CHECK(test_strike_window() == 0);
    CHECK(test_strike_wait() == 0);
    CHECK(test_hurt_ignores_hit() == 0);
    CHECK(test_strikes_back_after_three() == 0);
    CHECK(test_defeated() == 0);
    return 0;
}
