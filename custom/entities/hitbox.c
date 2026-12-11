#include "hitbox.h"
#include <stddef.h>

bool hitbox_overlap(hit_pos attacker, bool flipped, hit_attack a, hit_pos target, hit_body b)
{
    /* False if a.depth < 0 */
    if (a.depth < 0) {
        return false;
    }

    /* Check Y/depth axis: |attacker.y - target.y| <= a.depth + b.depth */
    int16_t dy = attacker.y - target.y;
    if (dy < 0) {
        dy = -dy;
    }
    if (dy > (int32_t)(a.depth + b.depth)) {
        return false;
    }

    /* X axis: |attacker.x + (flipped ? -a.x : a.x) - target.x| <= a.width + b.half_width */
    int16_t ax = flipped ? -a.x : a.x;
    int16_t dx = attacker.x + ax - target.x;
    if (dx < 0) {
        dx = -dx;
    }
    if (dx > (int32_t)(a.width + b.half_width)) {
        return false;
    }

    /* Z/height axis check */
    int32_t d = (int32_t)(attacker.height + a.y) - target.height;
    if (d >= 0) {
        return d <= (int32_t)(a.height + b.height);
    } else {
        return -d <= (int32_t)(a.height + b.height);
    }
}
