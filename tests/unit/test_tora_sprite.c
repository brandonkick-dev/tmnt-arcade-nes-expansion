#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "tora_sprite.h"

static void expect(uint8_t expr, const char *msg)
{
    if (!expr) {
        printf("FAIL: %s\n", msg);
    }
}

/* Test that idle mode always returns IDLE pose */
static void test_pose_idle(void)
{
    struct {
        uint8_t mode;
    } t[] = {
        [0] = { TORA_IDLE },
    };

    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        const boss_tora t_struct = { .mode = t[i].mode };
        expect(tora_pose(&t_struct) == TORA_POSE_IDLE, "idle mode is IDLE pose");
    }
}

/* Test that patrol_walk alternates between WALK_A and WALK_B based on timer */
static void test_pose_walk(void)
{
    struct {
        uint8_t mode;
        uint16_t timer_value;
    } cases[] = {
        [0] = { TORA_PATROL_WALK, 0 },       /* timer=0 -> (0/8)&1=0 -> WALK_A */
        [1] = { TORA_PATROL_WALK, 7 },       /* timer=7 -> (7/8)&1=0 -> WALK_A */
        [2] = { TORA_PATROL_WALK, 8 },       /* timer=8 -> (8/8)&1=1 -> WALK_B */
        [3] = { TORA_PATROL_WALK, 15 },      /* timer=15 -> (15/8)&1=1 -> WALK_B */
        [4] = { TORA_PATROL_WALK, 16 },      /* timer=16 -> (16/8)&1=0 -> WALK_A */
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const boss_tora t_struct = { .mode = cases[i].mode, .timer = cases[i].timer_value };
        tora_pose_id expected;
        if (((cases[i].timer_value / 8) & 1) == 0) {
            expected = TORA_POSE_WALK_A;
        } else {
            expected = TORA_POSE_WALK_B;
        }
        expect(tora_pose(&t_struct) == expected, "patrol walk pose matches timing");
    }
}

/* Test that leap attack always returns LEAP pose */
static void test_pose_leap(void)
{
    const boss_tora t = { .mode = TORA_LEAP_ATTACK };
    expect(tora_pose(&t) == TORA_POSE_LEAP, "leap attack is LEAP pose");
}

/* Test that ice breath always returns BREATH pose */
static void test_pose_breath(void)
{
    const boss_tora t = { .mode = TORA_ICE_BREATH_PROJ };
    expect(tora_pose(&t) == TORA_POSE_BREATH, "ice breath is BREATH pose");
}

/* Test that hurt always returns HURT pose */
static void test_pose_hurt(void)
{
    const boss_tora t = { .mode = TORA_HURT };
    expect(tora_pose(&t) == TORA_POSE_HURT, "hurt is HURT pose");
}

/* Test that defeated always returns DOWN pose */
static void test_pose_defeated(void)
{
    const boss_tora t = { .mode = TORA_DEFEATED };
    expect(tora_pose(&t) == TORA_POSE_DOWN, "defeated is DOWN pose");
}

/* Test sprite entry encode with the spec parameters */
static void test_encode_basic(void)
{
    uint8_t out[8];
    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, false);

    printf("Sprite entry: ");
    for (int i = 0; i < 8; i++) {
        printf("%02X ", out[i]);
    }
    printf("\n");

    /* Calculate expected values */
    uint8_t expected_1 = (6 << 5) | ((uint32_t)(0x3250 >> 8) & 0x1F);  /* should be 0xC2 */
    uint8_t expected_6 = ((0x123 >> 8) & 1) | 0;                         /* out[6] high bit and flip bit */

    printf("Expected: %02X %02X %02X %02X %02X %02X %02X %02X\n",
           0x85, expected_1, 0x50,
           (((uint32_t)(0x3250 >> 13) & 1) << 4) | (8 & 0x0F),
           (uint8_t)((0x0A0 >> 8) & 1), 0xA0,
           ((uint8_t)((0x123 >> 8) & 1)) | 0, 0x23);

    expect(out[0] == 0x85, "out[0] is 0x85");
    expect(out[1] == expected_1, "out[1] is 0xC2");
    expect(out[2] == 0x50, "out[2] is 0x50");
    expect(out[3] == (((uint32_t)(0x3250 >> 13) & 1) << 4) | (8 & 0x0F), "out[3] encodes code and bank");
    expect(out[4] == ((uint8_t)((0x0A0 >> 8) & 1)), "out[4] high bit of y");
    expect(out[5] == 0xA0, "out[5] is 0xA0");
    expect(out[6] == expected_6, "out[6] high bit of x");
    expect(out[7] == 0x23, "out[7] is 0x23");
}

/* Test sprite entry encode with flip_x=true */
static void test_encode_flipped(void)
{
    uint8_t out[8];
    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, true);

    printf("Flipped sprite entry: ");
    for (int i = 0; i < 8; i++) {
        printf("%02X ", out[i]);
    }
    printf("\n");

    /* With flip_x=true, out[6] should have the flip bit set (value 2) in addition to high bit */
    uint8_t expected_6 = ((uint8_t)((0x123 >> 8) & 1)) | 2;

    expect(out[0] == 0x85, "out[0] is 0x85");
    expect(out[1] == ((6 << 5) | ((uint32_t)(0x3250 >> 8) & 0x1F)), "out[1] unchanged");
    expect(out[7] == 0x23, "out[7] is 0x23");
    expect(out[6] == expected_6, "out[6] includes flip bit (value 0x03)");
}

static void run_all_tests(void)
{
    printf("=== Test suite for tora_sprite ===\n\n");

    test_pose_idle();
    printf("--- Idle pose tests complete ---\n\n");

    test_pose_walk();
    printf("--- Walk pose tests complete ---\n\n");

    test_pose_leap();
    printf("--- Leap pose tests complete ---\n\n");

    test_pose_breath();
    printf("--- Breath pose tests complete ---\n\n");

    test_pose_hurt();
    printf("--- Hurt pose tests complete ---\n\n");

    test_pose_defeated();
    printf("--- Defeated pose tests complete ---\n\n");

    test_encode_basic();
    printf("--- Encode basic tests complete ---\n\n");

    test_encode_flipped();
    printf("--- Flipped encode tests complete ---\n\n");
}

int main(void)
{
    run_all_tests();
    return 0;
}
