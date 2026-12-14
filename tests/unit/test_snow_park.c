/* Tests for snow_park_camera_limit and snow_park_slide.

   Camera limit rules from BOLT_PLAN:
   - After reset it is FX(256)
   - After stepping into wave 0 it is FX(256)
   - After defeating all 3 it is FX(576)
   - After all three waves are beaten it is FX(1056)

   Ice slide rules from BOLT_PLAN:
   - Speed 0, walk 0x200: returns 0, speed 0x200
   - Then walk 0: returns 0x1F0
   - After 31 more calls it returns 0 and stays 0
   - Walk -0x500 sets speed -0x300 (clamped)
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

static void check_fxf(fx_t got, fx_t expected, const char *msg) {
    if (got != expected) {
        printf("FAIL: %s (got 0x%X (%d), expected 0x%X (%d))\n", msg, (unsigned)got, (int)got, (unsigned)expected, (int)expected);
        failed++;
    }
}

int main(void) {
    snow_park_state state;

    /* 1. After reset, camera_limit == FX(256).
       State: camera_x=0, next_wave=0, enemies_alive=0.
       enemies_alive==0 && next_wave(0) < 3 => return waves[0].trigger_x = FX(256). */
    memset(&state, 0, sizeof(state));
    snow_park_reset(&state);
    check(snow_park_camera_limit(&state), FX(256), "after reset => FX(256)");

    /* 2. After stepping into wave 0: enemies alive = 3, camera_x = FX(256).
       enemies_alive > 0 => return camera_x = FX(256). */
    memset(&state, 0, sizeof(state));
    snow_park_reset(&state);
    /* Simulate stepping the camera past wave 0 trigger. */
    int wave = snow_park_step(&state, FX(1024));
    (void)wave; /* wave should be 0 */
    check_int(wave, 0, "step triggers wave 0");
    check(snow_park_camera_limit(&state), FX(256), "in wave 0 => FX(256)");

    /* 3. After defeating all 3 enemies in wave 0: enemies_alive=0, next_wave=1, camera_x=FX(256).
       enemies_alive==0 && next_wave(1) < 3 => return waves[1].trigger_x = FX(576). */
    for (int i = 0; i < 3; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(576), "after defeating all 3 => FX(576)");

    /* 4. After all three waves are beaten: enemies_alive=0, next_wave=3.
       next_wave(3) >= SNOW_PARK_WAVES => return registry camera_max_x = FX(1056). */
    /* Step past wave 1 trigger */
    wave = snow_park_step(&state, FX(1024));
    check_int(wave, 1, "step triggers wave 1");
    /* Defeat wave 1 enemies */
    for (int i = 0; i < 4; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(896), "after wave 1 => the third wave's trigger");
    /* Step past wave 2 trigger */
    wave = snow_park_step(&state, FX(1024));
    check_int(wave, 2, "step triggers wave 2");
    /* Defeat wave 2 enemies */
    for (int i = 0; i < 5; i++) {
        snow_park_enemy_defeated(&state);
    }
    check(snow_park_camera_limit(&state), FX(1056), "after all three waves => FX(1056)");

    /* --- snow_park_slide tests --- */

    fx_t slide_speed = 0;
    fx_t ret;

    /* Test 1: Speed 0, walk 0x200 -> returns 0, speed becomes 0x200 (clamped) */
    ret = snow_park_slide(&slide_speed, 0x200);
    check_fxf(ret, 0, "Test 1a: returns 0 while walking");
    check_fxf(slide_speed, 0x200, "speed is 0x200 after walk");

    /* Test 2: Then walk 0 -> should decelerate by FX(0x10) per frame */
    ret = snow_park_slide(&slide_speed, 0);
    check_fxf(ret, 0x1F0, "Test 2a: first step returns decayed speed");
    check_fxf(slide_speed, 0x1F0, "speed is 0x1F0 after decay");

    /* Test 3: After 31 more calls - track speed from where we left off */
    fx_t current_speed = slide_speed;  /* Already decayed in Test 2a */
    for (int i = 0; i < 31; i++) {
        ret = snow_park_slide(&slide_speed, 0);
        /* Expected is either current_speed - 16 or 0 if already near zero */
        fx_t expected = fx_toward_zero(current_speed, 16);
        check_fxf(ret, expected, "Test 3: returns decayed speed each step");
        current_speed = slide_speed;  /* Update for next iteration */
    }
    /* From 0x1F0, decay by 0x10 each frame for 31 frames: 0x1F0 - 31*0x10 = 0 */
    check_fxf(slide_speed, 0, "speed reaches 0 after decay");
    check_fxf(ret, 0, "31st call returns 0");
    check_fxf(snow_park_slide(&slide_speed, 0), 0, "further call still returns 0");
    check_fxf(slide_speed, 0, "speed stays 0");

    /* Test 4: Walk -0x500 -> sets speed -0x300 (clamped) */
    slide_speed = 0;
    ret = snow_park_slide(&slide_speed, -0x500);
    check_fxf(ret, 0, "Test 4a: returns 0 while walking negative");
    check_fxf(slide_speed, -0x300, "speed clamped to -0x300");

    /* --- end snow_park_slide tests --- */

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
