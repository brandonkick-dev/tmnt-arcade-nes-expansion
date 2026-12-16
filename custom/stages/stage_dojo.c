#include "stages/stage_dojo.h"

/* Waves: (trigger camera x, enemies) - Foot soldiers at stages 4, 5, 6 */
static const struct { fx_t trigger_x; uint8_t count; } dojo_waves[] = {
    { FX(160),  4 },
    { FX(480),  5 },
    { FX(800),  6 },
};

void dojo_reset(dojo_state *s) {
    s->camera_x = 0;
    s->next_wave = 0;
    s->enemies_alive = 0;
    s->clock = 0;
    for (unsigned i = 0; i < DOJO_HAZARD_TURTLES; i++) {
        s->cooldown[i] = 0;
    }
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
    return FX(1056);
}

void dojo_hazard_tick(dojo_state *s) {
    s->clock = (s->clock + 1) % DOJO_HAZARD_PERIOD;
}

dojo_hazard_phase dojo_hazard_phase_now(const dojo_state *s) {
    uint16_t clock = s->clock;
    if (clock < 40) {
        return DOJO_HAZARD_OFF;
    } else if (clock < 80) {
        return DOJO_HAZARD_WARN;
    } else {
        return DOJO_HAZARD_LIVE;
    }
}

/* Hazard zones: [FX(352), FX(448)) and [FX(704), FX(800)) */
/* 96 px wide strips: the map's columns 12-14 and 23-25 (the layer starts 32 px in; dojo_map.c) */
bool dojo_hazard_at(fx_t stage_x) {
    return (stage_x >= FX(352) && stage_x < FX(448)) ||
           (stage_x >= FX(704) && stage_x < FX(800));
}

bool dojo_hazard_step(dojo_state *s, unsigned slot, fx_t stage_x, bool can_be_hurt) {
    if (slot >= DOJO_HAZARD_TURTLES) {
        return false;
    }
    if (s->cooldown[slot] > 0) {
        s->cooldown[slot]--;
    }
    if (dojo_hazard_phase_now(s) != DOJO_HAZARD_LIVE || s->cooldown[slot] > 0) {
        return false;
    }
    if (!can_be_hurt || !dojo_hazard_at(stage_x)) {
        return false;
    }
    s->cooldown[slot] = DOJO_HAZARD_COOLDOWN;
    return true;
}
