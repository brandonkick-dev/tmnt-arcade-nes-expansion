#include "boss_common.h"

void boss_walk_toward(fx_t *pos_x, int8_t *facing, fx_t target_x, fx_t speed, fx_t lo, fx_t hi)
{
    if (target_x != *pos_x) {
        *facing = (target_x > *pos_x) ? 1 : -1;
    }
    if (*facing == 1) {
        if (*pos_x < target_x) {
            *pos_x += speed;
            if (*pos_x > target_x) {
                *pos_x = target_x;
            }
        }
    } else {
        if (*pos_x > target_x) {
            *pos_x -= speed;
            if (*pos_x < target_x) {
                *pos_x = target_x;
            }
        }
    }
    *pos_x = fx_clamp(*pos_x, lo, hi);
}

uint8_t boss_hit_points_after(uint8_t hit_points, uint8_t damage)
{
    return hit_points > damage ? (uint8_t)(hit_points - damage) : 0;
}
