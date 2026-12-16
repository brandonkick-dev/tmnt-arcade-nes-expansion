#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include "stages/stage_dojo.h"
#include "stage_registry.h"

int main(void) {
    printf("Running dojo stage tests...\n");

    /* test_dojo_reset */
    {
        dojo_state s;
        dojo_reset(&s);
        assert(s.camera_x == 0);
        assert(s.next_wave == 0);
        assert(s.enemies_alive == 0);
        assert(s.clock == 0);
        printf("  test_dojo_reset: PASSED\n");
    }

    /* test_dojo_step_no_waves_initial */
    {
        dojo_state s = { .camera_x = 0 };
        int idx = dojo_step(&s, FX(1));
        assert(idx == DOJO_NO_WAVE);
        assert(s.camera_x == FX(1));   /* camera always advances when dx > 0 */
        assert(s.next_wave == 0);
        assert(s.enemies_alive == 0);
        printf("  test_dojo_step_no_waves_initial: PASSED\n");
    }

    /* test_dojo_step_first_wave */
    {
        dojo_state s = { .camera_x = 0 };
        int idx = dojo_step(&s, FX(160));
        assert(idx == DOJO_WAVE_1);   /* wave triggers at FX(160), returns index 0 */
        assert(s.camera_x == FX(160));
        assert(s.next_wave == 1);   /* incremented after returning 0 */
        assert(s.enemies_alive == 4);
        printf("  test_dojo_step_first_wave: PASSED\n");
    }

    /* test_dojo_step_camera_clamp */
    {
        dojo_state s;
        dojo_reset(&s);
        /* Advance to trigger wave at FX(160) */
        assert(dojo_step(&s, FX(256)) == DOJO_WAVE_1);
        s.enemies_alive = 0;   /* kill enemies to keep moving */

        /* Advance more without triggering other waves by resetting next_wave */
        s.next_wave = 3;   /* skip past wave triggers */
        for (int i = 0; i < 10; i++) {
            dojo_step(&s, FX(50));
        }
        /* Camera should have moved and will be somewhere before clamping */

        /* Test clamp: start past the triggers, near registry_max (FX(1056)) and move forward */
        dojo_state s2 = { .camera_x = FX(1050), .next_wave = 3, .enemies_alive = 0 };
        assert(dojo_step(&s2, FX(10)) == DOJO_NO_WAVE);
        assert(s2.camera_x == FX(1056));   /* clamp to registry max */
        printf("  test_dojo_step_camera_clamp: PASSED\n");
    }

    /* test_dojo_enemy_defeated */
    {
        dojo_state s = { .camera_x = 0, .enemies_alive = 3 };
        dojo_enemy_defeated(&s);
        assert(s.enemies_alive == 2);
        s.camera_x = FX(801); /* Past all wave triggers */
        fx_t limit = dojo_camera_limit(&s);
        assert(limit <= FX(1056)); /* DOJO's camera_max_x */
        printf("  test_dojo_enemy_defeated: PASSED\n");
    }

    /* test_dojo_enemy_defeated_no_underflow */
    {
        dojo_state s = { .enemies_alive = 0 };
        dojo_enemy_defeated(&s);
        assert(s.enemies_alive == 0);
        printf("  test_dojo_enemy_defeated_no_underflow: PASSED\n");
    }

    /* test_dojo_hazard_tick */
    {
        dojo_state s = { .clock = 0 };
        for (int i = 0; i < 120; i++) {
            dojo_hazard_tick(&s);
            assert(s.clock == ((uint16_t)(i + 1) % 120));
        }
        printf("  test_dojo_hazard_tick: PASSED\n");
    }

    /* test_dojo_hazard_phase_off */
    {
        dojo_state s = { .clock = 0 };
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_OFF);
        s.clock = 39;
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_OFF);
        printf("  test_dojo_hazard_phase_off: PASSED\n");
    }

    /* test_dojo_hazard_phase_warn */
    {
        dojo_state s = { .clock = 40 };
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_WARN);
        s.clock = 79;
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_WARN);
        printf("  test_dojo_hazard_phase_warn: PASSED\n");
    }

    /* test_dojo_hazard_phase_live */
    {
        dojo_state s = { .clock = 80 };
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_LIVE);
        s.clock = 119;
        assert(dojo_hazard_phase_now(&s) == DOJO_HAZARD_LIVE);
        printf("  test_dojo_hazard_phase_live: PASSED\n");
    }

    /* test_dojo_hazard_at_zones */
    {
        assert(!dojo_hazard_at(FX(351)));  /* just before zone */
        assert(dojo_hazard_at(FX(352)));   /* at start of zone */
        assert(dojo_hazard_at(FX(447)));   /* at end of zone (included) */
        assert(!dojo_hazard_at(FX(448)));  /* just after zone */
        assert(!dojo_hazard_at(FX(703)));  /* just before zone */
        assert(dojo_hazard_at(FX(704)));   /* at start of zone */
        assert(dojo_hazard_at(FX(799)));   /* at end of zone (included) */
        assert(!dojo_hazard_at(FX(800)));  /* just after zone */
        printf("  test_dojo_hazard_at_zones: PASSED\n");
    }

    /* test_dojo_camera_limit_registry_max */
    {
        dojo_state s = { .camera_x = FX(800), .next_wave = 3, .enemies_alive = 0 };
        fx_t limit = dojo_camera_limit(&s);
        assert(limit == FX(1056));  /* DOJO's camera_max_x from stage_registry */
        printf("  test_dojo_camera_limit_registry_max: PASSED\n");
    }

    /* test_dojo_step_negative_dx_ignored */
    {
        dojo_state s = { .camera_x = FX(100) };
        assert(dojo_step(&s, -FX(10)) == DOJO_NO_WAVE);
        assert(s.camera_x == FX(100));
        printf("  test_dojo_step_negative_dx_ignored: PASSED\n");
    }

    /* test_dojo_hazard_step: hurt only in a live strip, on the ground and hittable, then every 30 frames */
    {
        dojo_state s;
        dojo_reset(&s);
        for (int i = 0; i < DOJO_HAZARD_TURTLES; i++) assert(s.cooldown[i] == 0);

        s.clock = 79;   /* warning: not yet */
        assert(!dojo_hazard_step(&s, 0, FX(400), true));
        s.clock = 80;   /* live */
        assert(!dojo_hazard_step(&s, 0, FX(351), true));   /* off the strip */
        assert(!dojo_hazard_step(&s, 0, FX(448), true));
        assert(!dojo_hazard_step(&s, 0, FX(400), false));  /* in the air, down or already hit */
        assert(dojo_hazard_step(&s, 0, FX(400), true));    /* hurt */
        assert(s.cooldown[0] == DOJO_HAZARD_COOLDOWN);
        for (int i = 1; i < DOJO_HAZARD_COOLDOWN; i++) {
            assert(!dojo_hazard_step(&s, 0, FX(400), true));   /* the cooldown: 29 frames */
        }
        assert(dojo_hazard_step(&s, 0, FX(400), true));    /* the 30th frame: hurt again */
        assert(dojo_hazard_step(&s, 1, FX(720), true));    /* another turtle, the other strip, its own cooldown */
        assert(!dojo_hazard_step(&s, 1, FX(720), true));
        assert(!dojo_hazard_step(&s, DOJO_HAZARD_TURTLES, FX(400), true));   /* no such slot */
        s.clock = 0;    /* off: not hurt even with the cooldown over */
        s.cooldown[2] = 0;
        assert(!dojo_hazard_step(&s, 2, FX(400), true));
        printf("  test_dojo_hazard_step: PASSED\n");
    }

    printf("\nAll tests passed!\n");
    return 0;
}
