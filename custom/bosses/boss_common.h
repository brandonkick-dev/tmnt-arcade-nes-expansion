#ifndef TMNT_BOSS_COMMON_H
#define TMNT_BOSS_COMMON_H

#include <stdint.h>
#include "entities/fixed.h"

/* What Tora (boss_tora.c) and Shogun (boss_shogun.c) do the same (Task 3.15; SPIKE_03_SHOGUN.md "What Tora and Shogun share").
   Free functions on the fields, not a shared struct: each boss keeps its own struct and names, and its tests. */

/* One frame of a patrol walk: face the target (unchanged when on it), step 'speed' toward it without passing it, and stay
   inside [lo, hi] */
void boss_walk_toward(fx_t *pos_x, int8_t *facing, fx_t target_x, fx_t speed, fx_t lo, fx_t hi);

/* Hit points less 'damage', never below 0 */
uint8_t boss_hit_points_after(uint8_t hit_points, uint8_t damage);

#endif /* TMNT_BOSS_COMMON_H */
