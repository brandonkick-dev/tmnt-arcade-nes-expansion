#ifndef CUSTOM_ENTITIES_HITBOX_H
#define CUSTOM_ENTITIES_HITBOX_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { int16_t x, y, height; } hit_pos;              /* screen x, screen y (depth), height */
typedef struct { int16_t x, y, width, height, depth; } hit_attack;
typedef struct { int16_t half_width, height, depth; } hit_body;

bool hitbox_overlap(hit_pos attacker, bool flipped, hit_attack a, hit_pos target, hit_body b);

#endif /* CUSTOM_ENTITIES_HITBOX_H */
