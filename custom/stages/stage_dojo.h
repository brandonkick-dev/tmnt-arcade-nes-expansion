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
#define DOJO_HAZARD_PERIOD 120
#define DOJO_HAZARD_TURTLES 4        /* the turtles' slots */
#define DOJO_HAZARD_COOLDOWN 30      /* frames between one turtle's hurts */
#define DOJO_HAZARD_DAMAGE 1
#define DOJO_HAZARD_REACTION 2       /* a stagger */

typedef enum { DOJO_HAZARD_OFF, DOJO_HAZARD_WARN, DOJO_HAZARD_LIVE } dojo_hazard_phase;

typedef struct {
    fx_t camera_x;
    uint8_t next_wave;
    uint8_t enemies_alive;
    uint16_t clock;
    uint8_t cooldown[DOJO_HAZARD_TURTLES];   /* frames left before a turtle can be hurt again */
} dojo_state;

void dojo_reset(dojo_state *s);                 /* all zero */
int  dojo_step(dojo_state *s, fx_t wanted_dx);  /* as snow_park_step; waves (4, 5, 6) at FX(160), FX(480), FX(800); registry 102's camera bounds */
void dojo_enemy_defeated(dojo_state *s);        /* no underflow below 0 */
fx_t dojo_camera_limit(const dojo_state *s);    /* as snow_park_camera_limit: the next trigger, then the registry's max */
void dojo_hazard_tick(dojo_state *s);           /* clock = (clock + 1) % 120 */
dojo_hazard_phase dojo_hazard_phase_now(const dojo_state *s);   /* clock 0-39 OFF, 40-79 WARN, 80-119 LIVE */
bool dojo_hazard_at(fx_t stage_x);              /* [FX(352), FX(448)) or [FX(704), FX(800)) */

/* One frame of one turtle's (slot) exposure to the panels, called each frame after dojo_hazard_tick: true when it is hurt now
   (the phase live, it standing in a strip, 'can_be_hurt' (alive, hittable, on the ground) and its cooldown over; the cooldown
   then starts). The glue applies DOJO_HAZARD_DAMAGE and DOJO_HAZARD_REACTION */
bool dojo_hazard_step(dojo_state *s, unsigned slot, fx_t stage_x, bool can_be_hurt);
#endif /* TMNT_STAGE_DOJO_H */
