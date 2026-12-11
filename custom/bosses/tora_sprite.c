#include <stdint.h>
#include <stdbool.h>
#include "tora_sprite.h"

uint8_t tora_pose(const boss_tora *t)
{
    /* Mode mappings per spec */
    switch (t->mode) {
        case TORA_IDLE:
            return TORA_POSE_IDLE;

        case TORA_PATROL_WALK:
            /* WALK_A if (timer / 8) & 1 is 0, else WALK_B */
            if (((t->timer / 8) & 1) == 0) {
                return TORA_POSE_WALK_A;
            } else {
                return TORA_POSE_WALK_B;
            }

        case TORA_LEAP_ATTACK:
            return TORA_POSE_LEAP;

        case TORA_ICE_BREATH_PROJ:
            return TORA_POSE_BREATH;

        case TORA_HURT:
            return TORA_POSE_HURT;

        case TORA_DEFEATED:
            return TORA_POSE_DOWN;

        default:
            return TORA_POSE_IDLE;
    }
}

void sprite_entry_encode(uint8_t out[8], uint8_t priority, uint16_t code, uint8_t size, uint8_t bank,
                          int x_reg, int y_reg, bool flip_x)
{
    out[0] = 0x80 | (priority & 0x7F);
    out[1] = (size << 5) | ((code >> 8) & 0x1F);
    out[2] = code & 0xFF;
    out[3] = (((code >> 13) & 1) << 4) | (bank & 0x0F);
    out[4] = (y_reg >> 8) & 1;
    out[5] = y_reg & 0xFF;
    out[6] = ((x_reg >> 8) & 1) | (flip_x ? 2 : 0);
    out[7] = x_reg & 0xFF;
}
