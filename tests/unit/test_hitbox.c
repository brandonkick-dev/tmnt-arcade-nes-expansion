/* Tests for hitbox_overlap. Exits non-zero on any failure (no assert: NDEBUG must not hide failures). */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "hitbox.h"

static int failed = 0;

static void check(bool got, bool expected, const char *msg)
{
    if (got != expected) {
        printf("FAIL: %s (got %d, expected %d)\n", msg, got, expected);
        failed++;
    }
}

/* Baseline that overlaps on every axis: all positions 0, attack reach 16/32/16, body 8/40/16.
   Limits: depth 32, x 24, height above 72, height below 32. */
static const hit_attack A = { .x = 0, .y = 0, .width = 16, .height = 32, .depth = 16 };
static const hit_body   B = { .half_width = 8, .height = 40, .depth = 16 };

static bool hit(hit_pos att, bool flipped, hit_attack a, hit_pos tgt)
{
    return hitbox_overlap(att, flipped, a, tgt, B);
}

static void test_depth_axis(void)
{
    hit_pos att = { 0, 0, 0 };
    check(hit(att, false, A, (hit_pos){ 0, 32, 0 }), true,  "depth: +32 is on the limit");
    check(hit(att, false, A, (hit_pos){ 0, 33, 0 }), false, "depth: +33 is past the limit");
    check(hit(att, false, A, (hit_pos){ 0, -32, 0 }), true,  "depth: -32 is on the limit");
    check(hit(att, false, A, (hit_pos){ 0, -33, 0 }), false, "depth: -33 is past the limit");
}

static void test_x_axis(void)
{
    hit_pos att = { 0, 0, 0 };
    check(hit(att, false, A, (hit_pos){ 24, 0, 0 }), true,  "x: +24 is on the limit");
    check(hit(att, false, A, (hit_pos){ 25, 0, 0 }), false, "x: +25 is past the limit");
    check(hit(att, false, A, (hit_pos){ -24, 0, 0 }), true,  "x: -24 is on the limit");
    check(hit(att, false, A, (hit_pos){ -25, 0, 0 }), false, "x: -25 is past the limit");
}

static void test_height_axis(void)
{
    /* d = attacker.height + a.y - target.height */
    hit_pos tgt = { 0, 0, 0 };
    /* d >= 0: limit is a.height + b.height = 72 */
    check(hit((hit_pos){ 0, 0, 72 }, false, A, tgt), true,  "height: d=72 is on the limit");
    check(hit((hit_pos){ 0, 0, 73 }, false, A, tgt), false, "height: d=73 is past the limit");
    check(hit((hit_pos){ 0, 0, 0 }, false, A, tgt), true,  "height: d=0 hits");
    /* d < 0: limit is a.height = 32 (the body height does not count) */
    check(hit((hit_pos){ 0, 0, 0 }, false, A, (hit_pos){ 0, 0, 32 }), true,  "height: d=-32 is on the limit");
    check(hit((hit_pos){ 0, 0, 0 }, false, A, (hit_pos){ 0, 0, 33 }), false, "height: d=-33 is past the limit");
    /* a.y shifts the attack box up */
    hit_attack raised = A;
    raised.y = 10;
    check(hit((hit_pos){ 0, 0, 62 }, false, raised, tgt), true,  "height: a.y=10, d=72 is on the limit");
    check(hit((hit_pos){ 0, 0, 63 }, false, raised, tgt), false, "height: a.y=10, d=73 is past the limit");
}

static void test_flip(void)
{
    hit_attack a = { .x = 10, .y = 0, .width = 4, .height = 32, .depth = 16 };  /* x limit 4 + 8 = 12 */
    hit_pos att = { 100, 0, 0 };

    /* Facing right the box centre is at 110; flipped it is at 90. */
    check(hit(att, false, a, (hit_pos){ 110, 0, 0 }), true,  "flip: unflipped hits target at +10");
    check(hit(att, true,  a, (hit_pos){ 110, 0, 0 }), false, "flip: flipped misses target at +10");
    check(hit(att, false, a, (hit_pos){ 90, 0, 0 }), false, "flip: unflipped misses target at -10");
    check(hit(att, true,  a, (hit_pos){ 90, 0, 0 }), true,  "flip: flipped hits target at -10");
}

static void test_extreme_coordinates(void)
{
    /* Differences larger than int16_t must not wrap around into a false hit. */
    check(hit((hit_pos){ 30000, 0, 0 }, false, A, (hit_pos){ -30000, 0, 0 }), false, "wide x gap misses");
    check(hit((hit_pos){ 0, 30000, 0 }, false, A, (hit_pos){ 0, -30000, 0 }), false, "wide depth gap misses");
    check(hit((hit_pos){ 0, 0, 0 }, true, (hit_attack){ -32768, 0, 16, 32, 16 }, (hit_pos){ 0, 0, 0 }), false,
          "flipped a.x of -32768 does not wrap");
}

static void test_negative_depth(void)
{
    hit_attack a = A;
    a.depth = -1;
    check(hit((hit_pos){ 0, 0, 0 }, false, a, (hit_pos){ 0, 0, 0 }), false, "negative depth never hits");
    a.depth = 0;
    check(hit((hit_pos){ 0, 0, 0 }, false, a, (hit_pos){ 0, 0, 0 }), true, "depth 0 can hit");
}

int main(void)
{
    test_depth_axis();
    test_x_axis();
    test_height_axis();
    test_flip();
    test_extreme_coordinates();
    test_negative_depth();
    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
