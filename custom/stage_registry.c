#include <stddef.h>
#include "stage_registry.h"

static const custom_stage_def stages[] = {
    {
        CUSTOM_STAGE_SNOW_PARK,
        0,                          /* borrows stage 0 (the burning building's corridor) */
        FX(0),  FX(1056),           /* the corridor's travel: layer B from 32 to 1088 */
        FX(24), FX(104),
        "SNOWY CENTRAL PARK",
        1                           /* its end room: stage 1 (the apartment) */
    },
    {
        CUSTOM_STAGE_DOJO,
        0,                          /* borrows stage 0 (the burning building's corridor) */
        FX(0),  FX(1056),           /* the corridor's travel: layer B from 32 to 1088 */
        FX(24), FX(104),
        "HIGH-TECH DOJO",
        1                           /* its end room: stage 1 (the apartment) */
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
