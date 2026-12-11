#ifndef TMNT_STAGE_REGISTRY_H
#define TMNT_STAGE_REGISTRY_H

#include <stddef.h>
#include "entities/fixed.h"

#define CUSTOM_STAGE_SNOW_PARK 101
#define CUSTOM_STAGE_DOJO      102

typedef struct {
    uint8_t custom_id;
    uint8_t host_stage;          /* engine stage 0-9 whose code it borrows */
    fx_t camera_min_x, camera_max_x;
    fx_t floor_top_y, floor_bottom_y;
    const char *title;
} custom_stage_def;

const custom_stage_def *stage_registry_find(uint8_t custom_id);   /* NULL if unknown */
size_t stage_registry_count(void);

#endif /* TMNT_STAGE_REGISTRY_H */
