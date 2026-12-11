#include "custom_stage.h"

/* Singleton: the currently active custom stage definition. */
static const custom_stage_def *current = NULL;

void custom_stage_start(uint8_t custom_id) {
    const custom_stage_def *def = stage_registry_find(custom_id);
    if (def != NULL) {
        current = def;
    } else {
        /* Unknown custom_id: turn the stage off. */
        current = NULL;
    }
}

void custom_stage_stop(void) {
    current = NULL;
}

const custom_stage_def *custom_stage_current(void) {
    return current;
}