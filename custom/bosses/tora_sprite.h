#ifndef TMNT_TORA_SPRITE_H
#define TMNT_TORA_SPRITE_H

#include <stdint.h>
#include "boss_tora.h"

typedef enum { TORA_POSE_IDLE, TORA_POSE_WALK_A, TORA_POSE_WALK_B, TORA_POSE_LEAP, TORA_POSE_BREATH,
               TORA_POSE_HURT, TORA_POSE_DOWN, TORA_POSE_PUFF, TORA_POSE_COUNT } tora_pose_id;

#define TORA_FIRST_CELL  0x3240        /* pose p uses cells TORA_FIRST_CELL + p * 16 */
#define TORA_SPRITE_BANK 8
#define SPRITE_SIZE_4X4  6

uint8_t tora_pose(const boss_tora *t);
void sprite_entry_encode(uint8_t out[8], uint8_t priority, uint16_t code, uint8_t size, uint8_t bank,
                          int x_reg, int y_reg, bool flip_x);

#endif /* TMNT_TORA_SPRITE_H */
