/* Tests for snow_park_camera_limit.

   Camera limit rules from BOLT_PLAN:
   - After reset it is FX(384)
   - After stepping into wave 0 it is FX(384)
   - After defeating all 3 it is FX(832)
   - After all three waves are beaten it is FX(1568)
*/

#include <stdio.h>
#include <string.h>
#include "stages/stage_snow_park.h"

static int failed = 0;

static void check(fx_t got, fx_t expected, const char *msg) {
    if (got != expected) {
        printf("FAIL: %s (got %d, expected %d)\n", msg, (int)got, (int)expected);
        failed++;
    }
}

static void check_int(int got, int expected, const char *msg) {
    if (got != expected) {
        printf("FAIL: %s (got %d, expected %d)\n", msg, got, expected);
        failed++;
    }
}

int main(void) {
    snow_park_state state;

    /* 1. After reset, camera_limit == FX(384).
       State: camera_x=0, next_wave=0, enemies_alive=0.
       enemies_alive==0 && next_wave(0) < 3 => return waves[0].trigger_x = FX(384). */
    memset(&state, 0, sizeof(state));
    snow_park_reset(&state);
    check(snow_park_camera_limit(&state), FX(384), "after reset => FX(384)");

    /* 2. After stepping into wave 0: enemies alive = 3, camera_x = FX(384).
       enemies_alive > 0 => return camera_x = FX(384). */
    memset(&state, 0, sizeof(state));
    snow_park_reset(&state);
    /* Simulate stepping the camera past wave 0 trigger. */
    int wave = snow_park_step(&state, FX(1536));
    (void)wave; /* wave should be 0 */
    check_int(wave, 0, "step triggers wave 0");
    check(snow_park_camera_limit(&state), FX(384), "in wave 0 => FX(384)");

    /* 3. After defeating all 3 enemies in wave 0: enemies_alive=0, next_wave=1, camera_x=FX(384).
       enemies_alive==0 && next_wave(1) < 3 => return waves[1].trigger_x = FX(832). */
    for (int i = 0; i < 3; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(832), "after defeating all 3 => FX(832)");

    /* 4. After all three waves are beaten: enemies_alive=0, next_wave=3.
       next_wave(3) >= SNOW_PARK_WAVES => return registry camera_max_x = FX(1568). */
    /* Step past wave 1 trigger */
    wave = snow_park_step(&state, FX(1536));
    check_int(wave, 1, "step triggers wave 1");
    /* Defeat wave 1 enemies */
    for (int i = 0; i < 4; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(1280), "after wave 1 => the third wave's trigger");
    /* Step past wave 2 trigger */
    wave = snow_park_step(&state, FX(1536));
    check_int(wave, 2, "step triggers wave 2");
    /* Defeat wave 2 enemies */
    for (int i = 0; i < 5; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(1568), "after all three waves => FX(1568)");

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
