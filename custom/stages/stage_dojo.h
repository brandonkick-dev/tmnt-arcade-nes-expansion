#ifndef TMNT_STAGE_DOJO_H
#define TMNT_STAGE_DOJO_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "../entities/fixed.h"
#include "stage_registry.h"

#define DOJO_WAVES     3
#define DOJO_NO_WAVE   (-1)
#define DOJO_WAVE_1    0
#define DOJO_WAVE_2    1
#define DOJO_WAVE_3    2

typedef struct {
    fx_t camera_x;
    uint8_t next_wave;
    uint8_t enemies_alive;
} dojo_state;

void dojo_reset(dojo_state *s);                 /* all zero */
int  dojo_step(dojo_state *s, fx_t wanted_dx);  /* as snow_park_step; waves (4, 5, 6) at FX(256), FX(704), FX(1152); registry 102's camera bounds */
void dojo_enemy_defeated(dojo_state *s);        /* no underflow below 0 */
fx_t dojo_camera_limit(const dojo_state *s);    /* as snow_park_camera_limit: the next trigger, then the registry's max */
#endif /* TMNT_STAGE_DOJO_H */
