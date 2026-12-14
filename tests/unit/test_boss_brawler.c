#include <stdio.h>
#include <string.h>
#include "bosses/boss_brawler.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

#define HOME_X  FX(200)
#define HOME_Y  FX(50)
#define FAR_X   FX(400)     /* out of reach */

static boss_brawler at_home(void)
{
    boss_brawler b;

    memset(&b, 0xAA, sizeof(b));    /* (so that init has to set every field) */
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
    CHECK(b.timer == 0 && b.strike_wait == 0 && b.charge_wait == BRAWLER_CHARGE_WAIT && b.hits_taken == 0 && b.strike_back == 0);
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

    run(&b, BRAWLER_IDLE_FRAMES, HOME_X + FX(5000), HOME_Y);
    for (unsigned frame = 0; frame < 1000; frame++)
        run(&b, 1, HOME_X + FX(5000), b.pos_y + FX(20));    /* (always off his row, so that he does not charge) */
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

    brawler_set_arena(&b, FX(0), FX(500), b.pos_y, FX(90));
    run(&b, 10, FAR_X, FX(20));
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

/* Walking, ready to charge */
static boss_brawler ready(void)
{
    boss_brawler b = at_home();

    b.mode = BRAWLER_WALK;
    b.charge_wait = 0;
    return b;
}

static int test_charges_when_far_on_row(void)
{
    boss_brawler b = ready();

    run(&b, 1, HOME_X + FX(200), HOME_Y);
    CHECK(b.mode == BRAWLER_CHARGE && b.timer == 0 && b.pos_x == HOME_X && !brawler_charge_live(&b));
    b = ready();
    run(&b, 1, HOME_X - FX(51), HOME_Y - FX(8));    /* just out of reach, at the row's edge, to the left */
    CHECK(b.mode == BRAWLER_CHARGE);
    return 0;
}

static int test_no_charge_near_or_off_row(void)
{
    boss_brawler b = ready();

    run(&b, 1, HOME_X + FX(50), HOME_Y);
    CHECK(b.mode == BRAWLER_STRIKE);
    b = ready();
    run(&b, 1, HOME_X + FX(200), HOME_Y + FX(9));
    CHECK(b.mode == BRAWLER_WALK);
    b = ready();
    b.strike_wait = 10;                             /* near, and not yet able to strike: he stands */
    run(&b, 1, HOME_X + FX(30), HOME_Y);
    CHECK(b.mode == BRAWLER_WALK && b.pos_x == HOME_X);
    return 0;
}

static int test_charge_waits(void)
{
    boss_brawler b = at_home();

    for (unsigned frame = 1; frame < BRAWLER_CHARGE_WAIT; frame++) {
        run(&b, 1, HOME_X + FX(1000), HOME_Y);
        CHECK(b.mode != BRAWLER_CHARGE);
    }
    run(&b, 1, HOME_X + FX(1000), HOME_Y);
    CHECK(b.mode == BRAWLER_CHARGE);

    /* and as long again after a charge */
    brawler_set_arena(&b, FX(0), b.pos_x + FX(5), FX(0), FX(100));
    run(&b, BRAWLER_CHARGE_WINDUP + 2, HOME_X + FX(1000), HOME_Y);
    CHECK(b.mode == BRAWLER_IDLE && b.charge_wait == BRAWLER_CHARGE_WAIT);
    brawler_set_arena(&b, FX(0), FX(2000), FX(0), FX(100));
    for (unsigned frame = 1; frame < BRAWLER_CHARGE_WAIT; frame++) {
        run(&b, 1, HOME_X + FX(1000), HOME_Y);
        CHECK(b.mode != BRAWLER_CHARGE);
    }
    run(&b, 1, HOME_X + FX(1000), HOME_Y);
    CHECK(b.mode == BRAWLER_CHARGE);
    return 0;
}

/* A charge just begun, toward a target at the given place */
static boss_brawler charging(fx_t target_x)
{
    boss_brawler b = ready();

    run(&b, 1, target_x, HOME_Y);
    return b;
}

static int test_windup_stands_still(void)
{
    boss_brawler b = charging(HOME_X + FX(200));

    for (unsigned frame = 1; frame <= BRAWLER_CHARGE_WINDUP; frame++) {
        run(&b, 1, HOME_X - FX(200), HOME_Y + FX(30));    /* the target has gone behind him: he looks once */
        CHECK(b.pos_x == HOME_X && b.pos_y == HOME_Y && b.facing == -1 && !brawler_charge_live(&b));
    }
    run(&b, 1, HOME_X + FX(200), HOME_Y);
    CHECK(b.pos_x == HOME_X - BRAWLER_CHARGE_SPEED && b.facing == -1 && brawler_charge_live(&b));
    return 0;
}

static int test_charge_ends_at_wall(void)
{
    for (int way = -1; way <= 1; way += 2) {
        const fx_t wall = HOME_X + way * FX(100);
        boss_brawler b = charging(HOME_X + way * FX(200));
        unsigned frames = 0;

        brawler_set_arena(&b, HOME_X - FX(100), HOME_X + FX(100), FX(0), FX(100));
        while (b.mode == BRAWLER_CHARGE && frames < 200) {
            run(&b, 1, HOME_X + way * FX(200), HOME_Y);
            frames++;
        }
        CHECK(frames == BRAWLER_CHARGE_WINDUP + 29);    /* 100 px at 3.5 px a frame */
        CHECK(b.mode == BRAWLER_IDLE && b.timer == 0 && b.pos_x == wall && !brawler_charge_live(&b));
    }
    return 0;
}

static int test_charge_drifts(void)
{
    static const struct { fx_t dy, moved; } cases[] = {
        { FX(10), BRAWLER_CHARGE_DRIFT }, { -FX(10), -BRAWLER_CHARGE_DRIFT },
        { FX(3), BRAWLER_CHARGE_DRIFT }, { FX(3) - 1, 0 }, { 0, 0 },
    };
    boss_brawler b;

    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        b = charging(HOME_X + FX(200));
        run(&b, BRAWLER_CHARGE_WINDUP, HOME_X + FX(200), HOME_Y + cases[i].dy);
        CHECK(b.pos_y == HOME_Y);
        run(&b, 1, HOME_X + FX(200), HOME_Y + cases[i].dy);
        CHECK(b.pos_y == HOME_Y + cases[i].moved);
    }

    b = charging(HOME_X + FX(200));                     /* and no further than the floor's edge */
    brawler_set_arena(&b, FX(0), FX(2000), FX(0), HOME_Y + FX(1));
    run(&b, BRAWLER_CHARGE_WINDUP + 5, HOME_X + FX(200), HOME_Y + FX(30));
    CHECK(b.pos_y == HOME_Y + FX(1));
    return 0;
}

static int test_charge_cannot_be_hit(void)
{
    boss_brawler b = charging(HOME_X + FX(200));

    CHECK(!brawler_take_hit(&b, 2));                    /* getting ready */
    run(&b, BRAWLER_CHARGE_WINDUP + 5, HOME_X + FX(200), HOME_Y);
    CHECK(brawler_charge_live(&b) && !brawler_take_hit(&b, 2));
    CHECK(b.health == BRAWLER_MAX_HEALTH && b.hits_taken == 0 && b.mode == BRAWLER_CHARGE);
    return 0;
}

/* A blow is aimed at where the target is as it starts, here one struck back to a target gone behind him */
static int test_strike_faces_target(void)
{
    boss_brawler b = at_home();

    for (unsigned hit = 1; hit <= BRAWLER_HITS_BACK; hit++) {
        CHECK(brawler_take_hit(&b, 2));
        run(&b, BRAWLER_HURT_FRAMES, HOME_X + FX(300), HOME_Y);
    }
    CHECK(b.mode == BRAWLER_STRIKE && b.facing == -1);
    run(&b, 1, HOME_X + FX(300), HOME_Y);
    CHECK(b.facing == 1);
    run(&b, 1, HOME_X - FX(300), HOME_Y);      /* and does not turn after that */
    CHECK(b.facing == 1);
    return 0;
}

static int test_hit_while_striking(void)
{
    boss_brawler b = at_home();

    run(&b, 1, HOME_X + FX(10), HOME_Y);
    CHECK(b.mode == BRAWLER_STRIKE && b.strike_back == 0);
    CHECK(brawler_take_hit(&b, 2));
    CHECK(b.mode == BRAWLER_HURT && b.health == BRAWLER_MAX_HEALTH - 2 && !brawler_strike_live(&b));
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
    CHECK(test_strike_faces_target() == 0);
    CHECK(test_hit_while_striking() == 0);
    CHECK(test_charges_when_far_on_row() == 0);
    CHECK(test_no_charge_near_or_off_row() == 0);
    CHECK(test_charge_waits() == 0);
    CHECK(test_windup_stands_still() == 0);
    CHECK(test_charge_ends_at_wall() == 0);
    CHECK(test_charge_drifts() == 0);
    CHECK(test_charge_cannot_be_hit() == 0);
    return 0;
}
