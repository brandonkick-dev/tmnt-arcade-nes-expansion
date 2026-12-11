/* Tests for tora_pose and sprite_entry_encode. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "tora_sprite.h"

static int failed = 0;

static void check(int got, int expected, const char *msg)
{
    if (got != expected) {
        printf("FAIL: %s (got 0x%X, expected 0x%X)\n", msg, (unsigned)got, (unsigned)expected);
        failed++;
    }
}

static void check_pose(int mode, int timer, int expected, const char *msg)
{
    const boss_tora t = { .mode = mode, .timer = timer };
    check(tora_pose(&t), expected, msg);
}

int main(void)
{
    check_pose(TORA_IDLE, 0, TORA_POSE_IDLE, "idle");
    check_pose(TORA_PATROL_WALK, 0, TORA_POSE_WALK_A, "walk, timer 0");
    check_pose(TORA_PATROL_WALK, 7, TORA_POSE_WALK_A, "walk, timer 7");
    check_pose(TORA_PATROL_WALK, 8, TORA_POSE_WALK_B, "walk, timer 8");
    check_pose(TORA_PATROL_WALK, 15, TORA_POSE_WALK_B, "walk, timer 15");
    check_pose(TORA_PATROL_WALK, 16, TORA_POSE_WALK_A, "walk, timer 16");
    check_pose(TORA_LEAP_ATTACK, 0, TORA_POSE_LEAP, "leap");
    check_pose(TORA_ICE_BREATH_PROJ, 0, TORA_POSE_BREATH, "ice breath");
    check_pose(TORA_HURT, 0, TORA_POSE_HURT, "hurt");
    check_pose(TORA_DEFEATED, 0, TORA_POSE_DOWN, "defeated");

    static const uint8_t expected[8] = { 0x85, 0xD2, 0x50, 0x18, 0x00, 0xA0, 0x03, 0x23 };
    uint8_t out[8];
    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, true);
    for (int i = 0; i < 8; i++) {
        char msg[32];
        snprintf(msg, sizeof msg, "flipped entry byte %d", i);
        check(out[i], expected[i], msg);
    }

    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, false);
    check(out[6], 0x01, "unflipped entry byte 6");

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
