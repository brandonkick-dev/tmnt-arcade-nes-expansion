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
        int idx = dojo_step(&s, FX(256));
        assert(idx == DOJO_WAVE_1);   /* wave triggers at FX(256), returns index 0 */
        assert(s.camera_x == FX(256));
        assert(s.next_wave == 1);   /* incremented after returning 0 */
        assert(s.enemies_alive == 4);
        printf("  test_dojo_step_first_wave: PASSED\n");
    }

    /* test_dojo_step_camera_clamp */
    {
        dojo_state s;
        dojo_reset(&s);
        /* Advance to trigger wave at FX(256) */
        assert(dojo_step(&s, FX(256)) == DOJO_WAVE_1);
        s.enemies_alive = 0;   /* kill enemies to keep moving */

        /* Advance more without triggering other waves by resetting next_wave */
        s.next_wave = 3;   /* skip past wave triggers */
        for (int i = 0; i < 10; i++) {
            dojo_step(&s, FX(50));
        }
        /* Camera should have moved and will be somewhere before clamping */

        /* Test clamp: start past the triggers, near registry_max (FX(1568)) and move forward */
        dojo_state s2 = { .camera_x = FX(1562), .next_wave = 3, .enemies_alive = 0 };
        assert(dojo_step(&s2, FX(10)) == DOJO_NO_WAVE);
        assert(s2.camera_x == FX(1568));   /* clamp to registry max */
        printf("  test_dojo_step_camera_clamp: PASSED\n");
    }

    /* test_dojo_enemy_defeated */
    {
        dojo_state s = { .camera_x = 0, .enemies_alive = 3 };
        dojo_enemy_defeated(&s);
        assert(s.enemies_alive == 2);
        s.camera_x = FX(1153); /* Past all wave triggers */
        fx_t limit = dojo_camera_limit(&s);
        assert(limit <= FX(1568)); /* DOJO's camera_max_x */
        printf("  test_dojo_enemy_defeated: PASSED\n");
    }

    /* test_dojo_enemy_defeated_no_underflow */
    {
        dojo_state s = { .enemies_alive = 0 };
        dojo_enemy_defeated(&s);
        assert(s.enemies_alive == 0);
        printf("  test_dojo_enemy_defeated_no_underflow: PASSED\n");
    }

    /* test_dojo_camera_limit_registry_max */
    {
        dojo_state s = { .camera_x = FX(1152), .next_wave = 3, .enemies_alive = 0 };
        fx_t limit = dojo_camera_limit(&s);
        assert(limit == FX(1568));  /* DOJO's camera_max_x from stage_registry */
        printf("  test_dojo_camera_limit_registry_max: PASSED\n");
    }

    /* test_dojo_step_negative_dx_ignored */
    {
        dojo_state s = { .camera_x = FX(100) };
        assert(dojo_step(&s, -FX(10)) == DOJO_NO_WAVE);
        assert(s.camera_x == FX(100));
        printf("  test_dojo_step_negative_dx_ignored: PASSED\n");
    }

    printf("\nAll tests passed!\n");
    return 0;
}
