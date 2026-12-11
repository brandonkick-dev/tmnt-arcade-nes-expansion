#include "custom/entities/hitbox.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

static void test_axis_limit_true(void)
{
    /* X axis: exactly on the limit should be true */
    hit_pos att_x = { .x = 0, .y = 0, .height = 64 };
    hit_attack ax = { .x = 0, .y = 0, .width = 16, .height = 32, .depth = 16 };
    hit_pos tgt_x = { .x = 16, .y = 0, .height = 48 };
    hit_body bx = { .half_width = 8, .height = 40, .depth = 16 };

    assert(hitbox_overlap(att_x, false, ax, tgt_x, bx) == true);
}

static void test_axis_limit_false(void)
{
    /* X axis: past the limit should be false */
    hit_pos att_x = { .x = 0, .y = 0, .height = 64 };
    hit_attack ax = { .x = 0, .y = 0, .width = 16, .height = 32, .depth = 16 };
    hit_pos tgt_x = { .x = 25, .y = 0, .height = 48 };
    hit_body bx = { .half_width = 8, .height = 40, .depth = 16 };

    assert(hitbox_overlap(att_x, false, ax, tgt_x, bx) == false);
}

static void test_y_axis_limit(void)
{
    /* Y axis: exactly on the limit */
    hit_pos att_y = { .x = 0, .y = 32, .height = 64 };
    hit_attack ay = { .x = 0, .y = 16, .width = 16, .height = 32, .depth = 16 };
    hit_pos tgt_y = { .x = 0, .y = 64, .height = 48 };
    hit_body by = { .half_width = 8, .height = 40, .depth = 16 };

    /* |32 - 64| = 32 == a.depth + b.depth = 32 (exactly on limit) */
    assert(hitbox_overlap(att_y, false, ay, tgt_y, by) == true);

    /* Past the limit - move attacker y higher so they're further apart */
    att_y.y = 40;  /* |40 - 64| = 24, still within range but closer to target */
    assert(hitbox_overlap(att_y, false, ay, tgt_y, by) == true);

    /* Move past the limit */
    att_y.y = 97;  /* |97 - 64| = 33 > 32 */
    assert(hitbox_overlap(att_y, false, ay, tgt_y, by) == false);
}

static void test_flipped_moves_box(void)
{
    /*
     * Flipping demonstrates changing which edge of the attacker's hitbox is checked:
     * - Normal (flipped=false): checks overlap using right-side perspective
     * - Flipped (flipped=true): checks overlap using left-side perspective
     *
     * The formula |attacker.x +/- a.x - target.x| changes based on flip sign.
     * To demonstrate meaningful difference, use larger a.x value.
     */

    /* Setup where flip makes the difference */
    hit_pos att = { .x = 100, .y = 32, .height = 64 };
    hit_body b = { .half_width = 8, .height = 40, .depth = 16 };

    /* Use larger a.x so sign change affects result significantly */
    hit_attack a_normal = { .x = 40, .y = 16, .width = 16, .height = 32, .depth = 16 };
    hit_pos target = { .x = 45, .y = 32, .height = 48 };

    /* Normal: |100 + 40 - 45| = |95| = 95 > a.width(16) + b.half_width(8) = 24 → false */
    assert(hitbox_overlap(att, false, a_normal, target, b) == false);

    /* Flipped: |100 - 40 - 45| = |15| = 15 <= 24 → true (now overlaps!) */
    assert(hitbox_overlap(att, true, a_normal, target, b) == true);
}

static void test_negative_depth_false(void)
{
    hit_pos att = { .x = 0, .y = 0, .height = 64 };
    hit_attack neg_depth = { .x = 0, .y = 0, .width = 16, .height = 32, .depth = -1 };
    hit_pos target = { .x = 0, .y = 0, .height = 48 };
    hit_body b = { .half_width = 8, .height = 40, .depth = 16 };

    assert(hitbox_overlap(att, false, neg_depth, target, b) == false);
}

static void test_z_axis_limit(void)
{
    /* Z/height axis: exactly on the limit */
    hit_pos att_z = { .x = 0, .y = 32, .height = 64 };
    hit_attack az = { .x = 0, .y = 24, .width = 16, .height = 32, .depth = 16 };
    hit_pos tgt_z = { .x = 0, .y = 48, .height = 48 };
    hit_body bz = { .half_width = 8, .height = 40, .depth = 16 };

    assert(hitbox_overlap(att_z, false, az, tgt_z, bz) == true);

    /* Past the limit in Z - should be false */
    /* d = (att.height + a.y) - target.height = (72 + 24) - 48 = 48 <= 32+40=72 → still overlaps */
    /* Need |d| > 72, so att.height needs to be much higher or lower */
    att_z.height = 97;  /* d = (97 + 24) - 48 = 73 > 72 */
    assert(hitbox_overlap(att_z, false, az, tgt_z, bz) == false);

    /* Exactly on limit: |d| == threshold should be true */
    att_z.height = 96;  /* d = (96 + 24) - 48 = 72 == 72 */
    assert(hitbox_overlap(att_z, false, az, tgt_z, bz) == true);
}

static void test_all_axes_combined(void)
{
    /* Combined test: all three axes at once */
    hit_pos att = { .x = 64, .y = 32, .height = 56 };
    hit_attack a = { .x = 8, .y = 16, .width = 20, .height = 28, .depth = 12 };
    hit_pos target = { .x = 72, .y = 34, .height = 50 };
    hit_body b = { .half_width = 9, .height = 38, .depth = 10 };

    /* Should overlap */
    assert(hitbox_overlap(att, false, a, target, b) == true);

    /* Move attacker too far - should not overlap */
    att.x = 100;
    assert(hitbox_overlap(att, false, a, target, b) == false);
}

int main(void)
{
    test_axis_limit_true();
    test_axis_limit_false();
    test_y_axis_limit();
    test_flipped_moves_box();
    test_negative_depth_false();
    test_z_axis_limit();
    test_all_axes_combined();

    return 0;
}
