#include <stdio.h>
#include <stdint.h>
#include "boss_common.h"

static int failed = 0;

static void check(long got, long expected, const char *what)
{
    if (got != expected) {
        printf("FAIL: %s (got %ld, expected %ld)\n", what, got, expected);
        failed++;
    }
}

int main(void)
{
    fx_t x;
    int8_t facing;

    /* walks toward a target on the right, facing it, a step a frame */
    x = FX(100); facing = -1;
    boss_walk_toward(&x, &facing, FX(200), 0x100, INT32_MIN, INT32_MAX);
    check(x, FX(100) + 0x100, "a step right");
    check(facing, 1, "faces right");

    /* and on the left */
    x = FX(100); facing = 1;
    boss_walk_toward(&x, &facing, FX(50), 0x100, INT32_MIN, INT32_MAX);
    check(x, FX(100) - 0x100, "a step left");
    check(facing, -1, "faces left");

    /* never passes the target */
    x = FX(100); facing = 1;
    boss_walk_toward(&x, &facing, FX(100) + 0x40, 0x100, INT32_MIN, INT32_MAX);
    check(x, FX(100) + 0x40, "stops on a target nearer than a step (right)");
    x = FX(100); facing = -1;
    boss_walk_toward(&x, &facing, FX(100) - 0x40, 0x100, INT32_MIN, INT32_MAX);
    check(x, FX(100) - 0x40, "stops on a target nearer than a step (left)");

    /* on the target: stays, keeps its facing */
    x = FX(100); facing = -1;
    boss_walk_toward(&x, &facing, FX(100), 0x100, INT32_MIN, INT32_MAX);
    check(x, FX(100), "stays on the target");
    check(facing, -1, "keeps its facing on the target");

    /* the arena clamps the walk, both ends */
    x = FX(100); facing = 1;
    boss_walk_toward(&x, &facing, FX(300), 0x100, FX(0), FX(100));
    check(x, FX(100), "clamped at the arena's right");
    x = FX(100); facing = -1;
    boss_walk_toward(&x, &facing, FX(0), 0x100, FX(100), FX(300));
    check(x, FX(100), "clamped at the arena's left");

    /* hit points: subtract, never below 0 */
    check(boss_hit_points_after(10, 3), 7, "hit points after 3");
    check(boss_hit_points_after(3, 3), 0, "exactly 0");
    check(boss_hit_points_after(2, 3), 0, "no underflow");
    check(boss_hit_points_after(0, 3), 0, "none left");
    check(boss_hit_points_after(255, 0), 255, "no damage");

    if (failed) {
        printf("%d check(s) failed\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
