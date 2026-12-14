#include <stddef.h>
#include "stage_registry.h"

static const custom_stage_def stages[] = {
    {
        CUSTOM_STAGE_SNOW_PARK,
        2,                          /* borrows stage 2 (street) */
        FX(0),  FX(2048),
        FX(24), FX(104),
        "SNOWY CENTRAL PARK",
        2                           /* one area: the host again */
    },
    {
        CUSTOM_STAGE_DOJO,
        8,                          /* borrows stage 8 (technodrome) */
        FX(0),  FX(960),
        FX(24), FX(104),
        "HIGH-TECH DOJO",
        8                           /* one area: the host again */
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
