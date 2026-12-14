#ifndef TMNT_STAGE_REGISTRY_H
#define TMNT_STAGE_REGISTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "entities/fixed.h"

#define CUSTOM_STAGE_SNOW_PARK 101
#define CUSTOM_STAGE_DOJO      102

typedef struct {
    uint8_t custom_id;
    uint8_t host_stage;          /* engine stage 0-9 whose code it borrows */
    fx_t camera_min_x, camera_max_x;
    fx_t floor_top_y, floor_bottom_y;
    const char *title;
    uint8_t end_stage;           /* the engine stage of the end room; equal to host_stage for a one-area stage */
} custom_stage_def;

const custom_stage_def *stage_registry_find(uint8_t custom_id);   /* NULL if unknown */
size_t stage_registry_count(void);
bool stage_registry_hosts(const custom_stage_def *def, uint8_t engine_stage);  /* host_stage or end_stage; false for NULL */

#endif /* TMNT_STAGE_REGISTRY_H */
