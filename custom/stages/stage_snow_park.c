#include "stages/stage_snow_park.h"

/* Waves: (trigger camera x, enemies) */
static const struct { fx_t trigger_x; uint8_t count; } waves[] = {
    { FX(256),  3 },
    { FX(576),  4 },
    { FX(896),  5 },
};

void snow_park_reset(snow_park_state *s) {
    s->camera_x = 0;
    s->next_wave = 0;
    s->enemies_alive = 0;
}

int snow_park_step(snow_park_state *s, fx_t wanted_dx) {
    const custom_stage_def *def = stage_registry_find(CUSTOM_STAGE_SNOW_PARK);
    if (!def) return SNOW_PARK_NO_WAVE;

    /* If enemies are alive, camera does not move */
    if (s->enemies_alive > 0) {
        return SNOW_PARK_NO_WAVE;
    }

    /* Add wanted_dx if positive (camera never goes back) */
    if (wanted_dx > 0) {
        s->camera_x += wanted_dx;
    }

    /* Clamp to registry bounds */
    s->camera_x = fx_clamp(s->camera_x, def->camera_min_x, def->camera_max_x);

    /* Check if a wave triggers */
    while (s->next_wave < SNOW_PARK_WAVES) {
        if (s->camera_x >= waves[s->next_wave].trigger_x) {
            s->camera_x = waves[s->next_wave].trigger_x;
            s->enemies_alive = waves[s->next_wave].count;
            int idx = s->next_wave;
            s->next_wave++;
            return idx;
        }
        break;
    }

    return SNOW_PARK_NO_WAVE;
}

void snow_park_enemy_defeated(snow_park_state *s) {
    if (s->enemies_alive > 0) {
        s->enemies_alive--;
    }
}

fx_t snow_park_apply_ice(fx_t speed, fx_t input_accel) {
    if (input_accel == 0) {
        return fx_toward_zero(speed, SNOW_ICE_DECEL);
    }
    return fx_clamp(speed + input_accel, -SNOW_MAX_SPEED, SNOW_MAX_SPEED);
}

/* Ice slide: returns the extra x movement this frame from sliding.
 * If walking (walked_dx != 0): set slide_speed to clamped walked_dx, return 0.
 * Else (coasting): apply ice friction and return slid amount. */
fx_t snow_park_slide(fx_t *slide_speed, fx_t walked_dx) {
    if (walked_dx != 0) {
        *slide_speed = fx_clamp(walked_dx, -SNOW_MAX_SPEED, SNOW_MAX_SPEED);
        return 0;  /* No extra slide movement while walking */
    }
    /* Coasting: apply ice friction */
    fx_t new_speed = snow_park_apply_ice(*slide_speed, 0);
    *slide_speed = new_speed;
    return new_speed;  /* Return the new speed as slide contribution */
}

fx_t snow_park_camera_limit(const snow_park_state *s) {
    if (s->enemies_alive > 0) {
        return s->camera_x;
    }
    if (s->next_wave < SNOW_PARK_WAVES) {
        return waves[s->next_wave].trigger_x;
    }
    /* All waves defeated: registry camera_max_x is the limit. */
    const custom_stage_def *def = stage_registry_find(CUSTOM_STAGE_SNOW_PARK);
    if (def != NULL) {
        return def->camera_max_x;
    }
    /* Fallback if registry is unavailable (e.g. unit tests without the registry). */
    return FX(1056);
}
