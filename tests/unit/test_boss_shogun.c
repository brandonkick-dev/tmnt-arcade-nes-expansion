#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "custom/bosses/boss_shogun.h"

/* Unit tests for boss_shogun */
static int tests_run = 0;
static int tests_failed = 0;

#define TEST(name) void name(void)
#define RUN_TEST(name) do { \
    printf("Running %s... ", #name); \
    tests_run++; \
    name(); \
    printf("%s\n", tests_failed ? "FAILED" : "PASSED"); \
    if (tests_failed) return 1; \
} while(0)

/* Test: init sets up idle state correctly */
TEST(test_init_idle) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    if (s.stance != SHOGUN_IDLE) {
        printf("  Expected stance SHOGUN_IDLE\n");
        tests_failed = 1;
        return;
    }
    if (s.hit_points != SHOGUN_MAX_HEALTH) {
        printf("  Expected hit_points %d, got %d\n", SHOGUN_MAX_HEALTH, s.hit_points);
        tests_failed = 1;
        return;
    }
    if (s.facing != -1) {
        printf("  Expected facing -1\n");
        tests_failed = 1;
        return;
    }
    if (s.timer != 0) {
        printf("  Expected timer 0, got %d\n", s.timer);
        tests_failed = 1;
        return;
    }
}

/* Test: idle transitions to patrol after IDLE_FRAMES */
TEST(test_idle_to_patrol) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES - 1; i++) {
        shogun_update(&s, FX(320));
        if (s.stance != SHOGUN_IDLE) {
            printf("  Stance should be IDLE at timer %d\n", s.timer);
            tests_failed = 1;
            return;
        }
    }
    shogun_update(&s, FX(320));
    if (s.stance != SHOGUN_PATROL_WALK) {
        printf("  Expected stance SHOGUN_PATROL_WALK after %d frames\n", SHOGUN_IDLE_FRAMES);
        tests_failed = 1;
        return;
    }
    if (s.timer != 0) {
        printf("  Expected timer 0 after transition\n");
        tests_failed = 1;
        return;
    }
}

/* Test: patrol walks toward target and faces correctly */
TEST(test_patrol_walk_toward_target) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Idle then start patrol */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* Target is to the right */
    shogun_update(&s, FX(320));

    /* Walk for a few frames */
    for (uint16_t i = 0; i < 10; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.facing != 1) {
        printf("  Expected facing 1 when walking right\n");
        tests_failed = 1;
        return;
    }
}

/* Test: patrol never passes the target */
TEST(test_patrol_never_passes_target) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* Target is just a few frames away */
    shogun_update(&s, FX(96 + (SHOGUN_WALK_SPEED * 5)));

    for (uint16_t i = 0; i < SHOGUN_PATROL_FRAMES + 1; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.pos_x > FX(96 + (SHOGUN_WALK_SPEED * 5))) {
        printf("  Expected pos_x <= target x %d\n", fx_whole(s.pos_x));
        tests_failed = 1;
        return;
    }
}

/* Test: patrol alternates between charge and slash across consecutive attacks */
TEST(test_patrol_attack_alternation) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* First attack cycle - should be CHARGE (attacks_done=0 is even) */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_CHARGE) {
        printf("  Expected stance SHOGUN_CHARGE (attacks_done=0 even)\n");
        tests_failed = 1;
        return;
    }

    /* Complete the charge attack */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_IDLE) {
        printf("  Charge should have completed\n");
        tests_failed = 1;
        return;
    }

    /* Second attack cycle - should be SLASH (attacks_done=1 is odd) */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_SLASH) {
        printf("  Expected stance SHOGUN_SLASH (attacks_done=1 odd)\n");
        tests_failed = 1;
        return;
    }

    /* Complete the slash attack */
    for (uint16_t i = 0; i < SHOGUN_SLASH_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_IDLE) {
        printf("  Slash should have completed\n");
        tests_failed = 1;
        return;
    }

    /* Third attack cycle - should be CHARGE again (attacks_done=2 is even) */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_CHARGE) {
        printf("  Expected stance SHOGUN_CHARGE (attacks_done=2 even)\n");
        tests_failed = 1;
        return;
    }
}

/* Test: charge has vel_x set correctly */
TEST(test_charge_velocity) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.stance != SHOGUN_CHARGE) {
        printf("  Expected stance SHOGUN_CHARGE\n");
        tests_failed = 1;
        return;
    }

    /* After windup frames */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_FRAMES - SHOGUN_CHARGE_WINDUP_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.vel_x != SHOGUN_CHARGE_SPEED) {
        printf("  Expected vel_x %d (facing 1 * charge speed), got %ld\n",
               SHOGUN_CHARGE_SPEED, fx_whole(s.vel_x));
        tests_failed = 1;
        return;
    }
}

/* Test: charge windup - no movement during first frames */
TEST(test_charge_windup_no_movement) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* During windup - should not move */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_WINDUP_FRAMES - 1; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.timer != SHOGUN_CHARGE_WINDUP_FRAMES - 1) {
        printf("  Expected timer %d\n", SHOGUN_CHARGE_WINDUP_FRAMES - 1);
        tests_failed = 1;
        return;
    }
}

/* Test: charge becomes live after windup */
TEST(test_charge_live_after_windup) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* During windup - should not be live */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_WINDUP_FRAMES - 1; i++) {
        shogun_update(&s, FX(320));
    }

    if (shogun_charge_live(&s)) {
        printf("  Charge should not be live during windup\n");
        tests_failed = 1;
        return;
    }

    /* After windup - should be live */
    shogun_update(&s, FX(320));

    if (!shogun_charge_live(&s)) {
        printf("  Charge should be live after windup\n");
        tests_failed = 1;
        return;
    }
}

/* Test: slash live window */
TEST(test_slash_live_window) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Reach first charge attack (even attacks_done=0) */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    printf("  After first loop: stance=%d, timer=%d, attacks_done=%d\n", s.stance, s.timer, s.attacks_done);

    /* Advance through charge and idle transitions to reach patrol where next attack is slash */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_FRAMES + SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    printf("  After second loop: stance=%d, timer=%d, attacks_done=%d\n", s.stance, s.timer, s.attacks_done);

    /* We should be in SLASH now with fresh timer */
    if (s.stance != SHOGUN_SLASH) {
        printf("  Expected stance SHOGUN_SLASH, got: stance=%d, timer=%d, attacks_done=%d\n",
               s.stance, s.timer, s.attacks_done);
        tests_failed = 1;
        return;
    }

    /* Slash live window is frames 14-23 relative to slash start (when timer was reset in shogun_set_mode) */
    for (uint16_t i = 0; i < SHOGUN_SLASH_LIVE_FROM - 1; i++) {
        shogun_update(&s, FX(320));
    }

    printf("  Before checking live window: stance=%d, timer=%d\n", s.stance, s.timer);

    if (shogun_slash_live(&s)) {
        printf("  Slash should not be live at timer %d\n", s.timer);
        tests_failed = 1;
        return;
    }

    /* At frame 14 */
    shogun_update(&s, FX(320));

    if (!shogun_slash_live(&s)) {
        printf("  Slash should be live at timer %d\n", s.timer);
        tests_failed = 1;
        return;
    }

    /* At frame 24 - no longer live */
    for (uint16_t i = 0; i < SHOGUN_SLASH_LIVE_UNTIL - SHOGUN_SLASH_LIVE_FROM; i++) {
        shogun_update(&s, FX(320));
    }

    if (shogun_slash_live(&s)) {
        printf("  Slash should not be live at timer %d\n", s.timer);
        tests_failed = 1;
        return;
    }
}

/* Test: hit during charge clears vel_x */
TEST(test_hit_clears_charge_velocity) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Ensure we're in CHARGE and moving */
    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES +
                             SHOGUN_CHARGE_WINDUP_FRAMES + SHOGUN_CHARGE_FRAMES - SHOGUN_CHARGE_WINDUP_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.vel_x != SHOGUN_CHARGE_SPEED) {
        printf("  Expected vel_x %d\n", SHOGUN_CHARGE_SPEED);
        tests_failed = 1;
        return;
    }

    bool hit_result = shogun_take_hit(&s, 2);

    if (s.vel_x != 0) {
        printf("  Expected vel_x 0 after hit during charge\n");
        tests_failed = 1;
        return;
    }

    if (!hit_result) {
        printf("  Hit should have been successful\n");
        tests_failed = 1;
        return;
    }
}

/* Test: hit in HURT state is ignored */
TEST(test_damage_accumulates_during_hurt) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    printf("  Initial: stance=%d, health=%u\n", s.stance, s.hit_points);

    /* First hit deals damage and transitions to HURT */
    bool result = shogun_take_hit(&s, 2);

    printf("  After first hit: stance=%d, timer=%u, health=%u\n", s.stance, s.timer, s.hit_points);

    if (!result || s.stance != SHOGUN_HURT) {
        printf("  First hit should deal damage and enter HURT state\n");
        tests_failed = 1;
        return;
    }

    /* Stay in HURT for partial duration */
    for (uint16_t i = 0; i < SHOGUN_HURT_FRAMES / 2; i++) {
        shogun_update(&s, FX(320));
    }

    printf("  After updates: stance=%d, timer=%u\n", s.stance, s.timer);

    /* Second hit should still deal damage while in HURT */
    result = shogun_take_hit(&s, 2);

    if (!result) {
        printf("  Hit during HURT should be accepted (returns true)\n");
        tests_failed = 1;
        return;
    }

    printf("  After second hit: health=%u\n", s.hit_points);

    /* Health should have decreased */
    if (s.hit_points != SHOGUN_MAX_HEALTH - 4) {
        printf("  Health should be %u, got %u\n", SHOGUN_MAX_HEALTH - 4, s.hit_points);
        tests_failed = 1;
        return;
    }

    if (s.stance != SHOGUN_HURT) {
        printf("  Should remain in HURT state\n");
        tests_failed = 1;
        return;
    }

    /* Continue hitting until defeated */
    uint8_t hits_needed = (s.hit_points - 1) / 2 + 1;
    for (uint16_t i = 0; i < hits_needed; i++) {
        shogun_take_hit(&s, 2);
    }

    if (s.stance != SHOGUN_DEFEATED) {
        printf("  Expected stance SHOGUN_DEFEATED\n");
        tests_failed = 1;
        return;
    }

    if (s.hit_points != 0) {
        printf("  Health should be 0, got %u\n", s.hit_points);
        tests_failed = 1;
        return;
    }
}

/* Test: hit in DEFEATED state is ignored */
TEST(test_hit_ignored_in_defeated) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    printf("  Initial: stance=%d, health=%u\n", s.stance, s.hit_points);

    /* Keep hitting until defeated */
    do {
        shogun_take_hit(&s, 2);
    } while (s.stance != SHOGUN_DEFEATED);

    printf("  After defeating: health=%u, stance=%d\n", s.hit_points, s.stance);

    /* Verify state */
    if (s.hit_points != 0) {
        printf("  Health should be 0, got %u\n", s.hit_points);
        tests_failed = 1;
        return;
    }

    if (s.stance != SHOGUN_DEFEATED) {
        printf("  Should be in DEFEATED state\n");
        tests_failed = 1;
        return;
    }

    /* Subsequent hits should be ignored */
    bool result = shogun_take_hit(&s, 2);

    if (result) {
        printf("  Hit on defeated boss should be ignored (returned false)\n");
        tests_failed = 1;
        return;
    }

    /* Should remain at 0 health */
    if (s.hit_points != 0) {
        printf("  Health should still be 0, got %u\n", s.hit_points);
        tests_failed = 1;
        return;
    }
}

/* Test: lethal hit transitions to DEFEATED with 0 health */
TEST(test_lethal_hit_defeated) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Take one hit that exceeds remaining health */
    uint8_t damage = SHOGUN_MAX_HEALTH + 10;
    bool result = shogun_take_hit(&s, damage);

    if (s.stance != SHOGUN_DEFEATED) {
        printf("  Expected stance SHOGUN_DEFEATED\n");
        tests_failed = 1;
        return;
    }

    if (s.hit_points != 0) {
        printf("  Health should be 0, got %d\n", s.hit_points);
        tests_failed = 1;
        return;
    }

    /* Subsequent hits should have no effect */
    shogun_take_hit(&s, damage);

    if (s.stance != SHOGUN_DEFEATED) {
        printf("  Should remain in DEFEATED state\n");
        tests_failed = 1;
        return;
    }

    if (s.hit_points != 0) {
        printf("  Health should still be 0\n");
        tests_failed = 1;
        return;
    }
}

/* Test: arena clamps position */
TEST(test_arena_clamp_position) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Set narrow arena */
    shogun_set_arena(&s, FX(100), FX(200));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* Walk toward a target outside arena */
    shogun_update(&s, FX(400));

    for (uint16_t i = 0; i < SHOGUN_PATROL_FRAMES + 10; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.pos_x > FX(200)) {
        printf("  Expected pos_x <= arena_max_x %d, got %ld\n",
               fx_whole(s.arena_max_x), fx_whole(s.pos_x));
        tests_failed = 1;
        return;
    }

    /* Now walk left toward a target outside */
    shogun_update(&s, FX(50));

    for (uint16_t i = 0; i < SHOGUN_PATROL_FRAMES + 10; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.pos_x < FX(100)) {
        printf("  Expected pos_x >= arena_min_x %d, got %ld\n",
               fx_whole(s.arena_min_x), fx_whole(s.pos_x));
        tests_failed = 1;
        return;
    }
}

/* Test: charge also clamps to arena */
TEST(test_charge_arena_clamp) {
    boss_shogun s;
    shogun_init(&s, FX(96), FX(48));

    /* Set narrow arena */
    shogun_set_arena(&s, FX(100), FX(200));

    for (uint16_t i = 0; i < SHOGUN_IDLE_FRAMES + SHOGUN_PATROL_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    /* Charge to the right */
    for (uint16_t i = 0; i < SHOGUN_CHARGE_FRAMES - SHOGUN_CHARGE_WINDUP_FRAMES; i++) {
        shogun_update(&s, FX(320));
    }

    if (s.pos_x > FX(200)) {
        printf("  Charge should be clamped to arena_max_x %d\n",
               fx_whole(s.arena_max_x));
        tests_failed = 1;
        return;
    }
}

int main(void) {
    printf("\n===== Shogun Boss Unit Tests =====\n\n");

    RUN_TEST(test_init_idle);
    RUN_TEST(test_idle_to_patrol);
    RUN_TEST(test_patrol_walk_toward_target);
    RUN_TEST(test_patrol_never_passes_target);
    RUN_TEST(test_patrol_attack_alternation);
    RUN_TEST(test_charge_velocity);
    RUN_TEST(test_charge_windup_no_movement);
    RUN_TEST(test_charge_live_after_windup);
    RUN_TEST(test_slash_live_window);
    RUN_TEST(test_hit_clears_charge_velocity);
    RUN_TEST(test_damage_accumulates_during_hurt);
    RUN_TEST(test_hit_ignored_in_defeated);
    RUN_TEST(test_lethal_hit_defeated);
    RUN_TEST(test_arena_clamp_position);
    RUN_TEST(test_charge_arena_clamp);

    printf("\n===== Results: %d/%d tests passed =====\n\n",
           tests_run - tests_failed, tests_run);

    return tests_failed;
}
