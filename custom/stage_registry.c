#include <stddef.h>
#include "stage_registry.h"

static const custom_stage_def stages[] = {
    {
        CUSTOM_STAGE_SNOW_PARK,
        0,                          /* borrows stage 0 (the burning building's corridor) */
        FX(0),  FX(1568),           /* the corridor's travel: the arcade's 1056 and one floor map (512) more */
        FX(24), FX(104),
        "SNOWY CENTRAL PARK",
        0                           /* one area: the boss is at the corridor's end */
    },
    {
        CUSTOM_STAGE_DOJO,
        0,                          /* borrows stage 0 (the burning building's corridor) */
        FX(0),  FX(1568),           /* the corridor's travel: the arcade's 1056 and one floor map (512) more */
        FX(24), FX(104),
        "HIGH-TECH DOJO",
        0                           /* one area: the boss is at the corridor's end */
    },
};

const custom_stage_def *stage_registry_find(uint8_t custom_id) {
    for (size_t i = 0; i < stage_registry_count(); i++) {
        if (stages[i].custom_id == custom_id) {
            return &stages[i];
        }
    }
    return NULL;
}

size_t stage_registry_count(void) {
    return sizeof(stages) / sizeof(stages[0]);
}

bool stage_registry_hosts(const custom_stage_def *def, uint8_t engine_stage) {
    return def != NULL && (def->host_stage == engine_stage || def->end_stage == engine_stage);
}
