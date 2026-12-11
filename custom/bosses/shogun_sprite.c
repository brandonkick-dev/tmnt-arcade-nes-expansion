#include <stdint.h>
#include "shogun_sprite.h"

uint8_t shogun_pose(const boss_shogun *s)
{
    /* Mode mappings per spec */
    switch (s->stance) {
        case SHOGUN_IDLE:
            return SHOGUN_POSE_IDLE;

        case SHOGUN_PATROL_WALK:
            /* WALK_A if (timer / 8) & 1 is 0, else WALK_B */
            if (((s->timer / 8) & 1) == 0) {
                return SHOGUN_POSE_WALK_A;
            } else {
                return SHOGUN_POSE_WALK_B;
            }

        case SHOGUN_CHARGE:
            return SHOGUN_POSE_CHARGE;

        case SHOGUN_SLASH:
            return SHOGUN_POSE_SLASH;

        case SHOGUN_HURT:
            return SHOGUN_POSE_HURT;

        case SHOGUN_DEFEATED:
            return SHOGUN_POSE_DOWN;

        default:
            return SHOGUN_POSE_IDLE;
    }
}
