#include <stdint.h>
#include <stdbool.h>
#include "tora_sprite.h"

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
