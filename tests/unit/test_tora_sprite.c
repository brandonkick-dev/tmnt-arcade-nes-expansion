/* Tests for sprite_entry_encode. Exits non-zero on any failure. */
#include <stdint.h>
#include <stdio.h>
#include "tora_sprite.h"

static int failed = 0;

static void check(int got, int expected, const char *msg)
{
    if (got != expected) {
        printf("FAIL: %s (got 0x%X, expected 0x%X)\n", msg, (unsigned)got, (unsigned)expected);
        failed++;
    }
}

int main(void)
{
    static const uint8_t expected[8] = { 0x85, 0xD2, 0x50, 0x18, 0x00, 0xA0, 0x03, 0x23 };
    uint8_t out[8];
    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, true);
    for (int i = 0; i < 8; i++) {
        char msg[32];
        snprintf(msg, sizeof msg, "flipped entry byte %d", i);
        check(out[i], expected[i], msg);
    }

    sprite_entry_encode(out, 5, 0x3250, 6, 8, 0x123, 0x0A0, false);
    check(out[6], 0x01, "unflipped entry byte 6");

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
