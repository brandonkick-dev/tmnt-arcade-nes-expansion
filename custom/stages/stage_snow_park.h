#ifndef TMNT_STAGE_SNOW_PARK_H
#define TMNT_STAGE_SNOW_PARK_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "../entities/fixed.h"
#include "../stage_registry.h"

#define SNOW_PARK_WAVES     3
#define SNOW_PARK_NO_WAVE   (-1)
#define SNOW_ICE_DECEL      0x10     /* speed lost per frame with no input */
#define SNOW_MAX_SPEED      0x300

typedef struct { fx_t camera_x; uint8_t next_wave; uint8_t enemies_alive; } snow_park_state;

void snow_park_reset(snow_park_state *s);                 /* all zero */
int  snow_park_step(snow_park_state *s, fx_t wanted_dx);  /* wave index started now, else SNOW_PARK_NO_WAVE */
void snow_park_enemy_defeated(snow_park_state *s);        /* no underflow below 0 */
fx_t snow_park_apply_ice(fx_t speed, fx_t input_accel);
fx_t snow_park_slide(fx_t *slide_speed, fx_t walked_dx);
fx_t snow_park_camera_limit(const snow_park_state *s);     /* furthest right camera may scroll */

#endif /* TMNT_STAGE_SNOW_PARK_H */
