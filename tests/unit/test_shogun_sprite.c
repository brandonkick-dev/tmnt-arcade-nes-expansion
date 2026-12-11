#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include "boss_shogun.h"
#include "shogun_sprite.h"

static int tests_run = 0;
static int tests_passed = 0;

/* Test every stance's pose mapping */
static void test_stance_pose(void)
{
    boss_shogun s;

    s.stance = SHOGUN_IDLE;
    assert(shogun_pose(&s) == SHOGUN_POSE_IDLE);
    s.stance = SHOGUN_PATROL_WALK;
    assert(shogun_pose(&s) == SHOGUN_POSE_WALK_A);
    s.stance = SHOGUN_CHARGE;
    assert(shogun_pose(&s) == SHOGUN_POSE_CHARGE);
    s.stance = SHOGUN_SLASH;
    assert(shogun_pose(&s) == SHOGUN_POSE_SLASH);
    s.stance = SHOGUN_HURT;
    assert(shogun_pose(&s) == SHOGUN_POSE_HURT);
    s.stance = SHOGUN_DEFEATED;
    assert(shogun_pose(&s) == SHOGUN_POSE_DOWN);

    tests_passed++;
    printf("[PASS] test_stance_pose\n");
}

/* Test WALK_A and WALK_B alternate every 8 timer frames */
static void test_walk_alternation(void)
{
    boss_shogun s;

    s.stance = SHOGUN_PATROL_WALK;

    /* At timer 0-7, should be WALK_A; at timer 8-15, should be WALK_B */
    for (int i = 0; i < 16; i++) {
        uint8_t pose = shogun_pose(&s);

        if (i < 8) {
            assert(pose == SHOGUN_POSE_WALK_A && "Walk should be A at timer 0-7");
        } else {
            assert(pose == SHOGUN_POSE_WALK_B && "Walk should be B at timer 8-15");
        }

        s.timer++;
    }

    tests_passed++;
    printf("[PASS] test_walk_alternation\n");
}

/* Test constants: first cell is a multiple of 16 */
static void test_first_cell_multiple_of_16(void)
{
    assert(SHOGUN_FIRST_CELL % 16 == 0);
    tests_passed++;
    printf("[PASS] test_first_cell_multiple_of_16\n");
}

/* Test last cell calculation: SHOGUN_FIRST_CELL + (SHOGUN_POSE_COUNT - 1) * 16 */
static void test_last_cell_bound(void)
{
    uint16_t last_cell = SHOGUN_FIRST_CELL + (SHOGUN_POSE_COUNT - 1) * 16;

    /* SHOGUN_FIRST_CELL=0x3400, POSE_COUNT=7, so last cell is 0x3400 + 6*16 = 0x3460 */
    assert(last_cell == 0x3460);
    tests_passed++;
    printf("[PASS] test_last_cell_bound\n");
}

/* Main test runner */
int main(void)
{
    test_stance_pose();
    test_walk_alternation();
    test_first_cell_multiple_of_16();
    test_last_cell_bound();

    printf("\n=== Shogun Sprite Tests ===\n");
    printf("All tests passed!\n");

    return 0;
}
