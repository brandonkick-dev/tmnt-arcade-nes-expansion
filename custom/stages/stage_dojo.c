#include "stages/stage_dojo.h"

/* Waves: (trigger camera x, enemies) - Foot soldiers at stages 4, 5, 6 */
static const struct { fx_t trigger_x; uint8_t count; } dojo_waves[] = {
    { FX(256),  4 },
    { FX(704),  5 },
    { FX(1152), 6 },
};

void dojo_reset(dojo_state *s) {
    s->camera_x = 0;
    s->next_wave = 0;
    s->enemies_alive = 0;
}

int dojo_step(dojo_state *s, fx_t wanted_dx) {
    const custom_stage_def *def = stage_registry_find(CUSTOM_STAGE_DOJO);
    if (!def) return DOJO_NO_WAVE;

    /* If enemies are alive, camera does not move */
    if (s->enemies_alive > 0) {
        return DOJO_NO_WAVE;
    }

    /* Add wanted_dx if positive (camera never goes back) */
    if (wanted_dx > 0) {
        s->camera_x += wanted_dx;
    }

    /* Clamp to registry bounds */
    s->camera_x = fx_clamp(s->camera_x, def->camera_min_x, def->camera_max_x);

    /* Check if a wave triggers */
    /* (one wave at most a call: the triggers are further apart than a step) */
    if (s->next_wave < DOJO_WAVES && s->camera_x >= dojo_waves[s->next_wave].trigger_x) {
        const int idx = s->next_wave;

        s->camera_x = dojo_waves[idx].trigger_x;
        s->enemies_alive = dojo_waves[idx].count;
        s->next_wave++;
        return idx;
    }

    return DOJO_NO_WAVE;
}

void dojo_enemy_defeated(dojo_state *s) {
    if (s->enemies_alive > 0) {
        s->enemies_alive--;
    }
}

fx_t dojo_camera_limit(const dojo_state *s) {
    if (s->enemies_alive > 0) {
        return s->camera_x;
    }
    if (s->next_wave < DOJO_WAVES) {
        return dojo_waves[s->next_wave].trigger_x;
    }
    /* All waves defeated: registry camera_max_x is the limit. */
    const custom_stage_def *def = stage_registry_find(CUSTOM_STAGE_DOJO);
    if (def != NULL) {
        return def->camera_max_x;
    }
    /* Fallback if registry is unavailable (e.g. unit tests without the registry). */
    return FX(1568);
}
