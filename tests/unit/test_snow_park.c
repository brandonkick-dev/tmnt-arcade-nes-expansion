#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include "stages/stage_snow_park.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void) {
    snow_park_state s;

    /* --- Basic reset --- */
    snow_park_reset(&s);
    CHECK(s.camera_x == 0);
    CHECK(s.next_wave == 0);
    CHECK(s.enemies_alive == 0);

    /* --- Headless camera run: step with FX(2) 5000 times --- */
    snow_park_reset(&s);

    int recorded_waves[SNOW_PARK_WAVES];
    int wave_count = 0;

    for (int i = 0; i < 5000; i++) {
        int wave = snow_park_step(&s, FX(2));

        if (wave >= 0 && wave < SNOW_PARK_WAVES) {
            /* Record the wave */
            recorded_waves[wave_count] = wave;
            wave_count++;

            /* Step once more: camera should NOT move (enemies alive) */
            fx_t prev = s.camera_x;
            int ret = snow_park_step(&s, FX(2));
            CHECK(ret == SNOW_PARK_NO_WAVE);
            CHECK(s.camera_x == prev);

            /* Defeat all enemies so camera resumes; defeat_count = enemies at trigger time */
            uint8_t defeat_count = s.enemies_alive;
            for (uint8_t e = 0; e < defeat_count; e++) {
                snow_park_enemy_defeated(&s);
            }
        }
    }

    /* Waves arrive as 0, 1, 2, once each */
    CHECK(wave_count == 3);
    CHECK(recorded_waves[0] == 0);
    CHECK(recorded_waves[1] == 1);
    CHECK(recorded_waves[2] == 2);

    /* Final camera clamped to FX(2048) */
    CHECK(s.camera_x == FX(2048));

    /* --- Negative wanted_dx does not move camera --- */
    snow_park_reset(&s);
    int ret = snow_park_step(&s, FX(-1));
    CHECK(ret == SNOW_PARK_NO_WAVE);
    CHECK(s.camera_x == 0);

    /* --- snow_park_apply_ice tests --- */
    CHECK(snow_park_apply_ice(0x100, 0) == 0xF0);
    CHECK(snow_park_apply_ice(0x2F0, 0x40) == SNOW_MAX_SPEED);
    /* no input accel at zero speed stays zero */
    CHECK(snow_park_apply_ice(0, 0) == 0);

    return 0;
}
