#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include "bosses/boss_tora.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void) {
    /* --- Init values --- */
    boss_tora t;
    fx_t start_x = FX(100);
    fx_t start_y = FX(50);
    tora_init(&t, start_x, start_y);
    CHECK(t.pos_x == start_x);
    CHECK(t.pos_y == start_y);
    CHECK(t.pos_height == 0);
    CHECK(t.vel_x == 0);
    CHECK(t.vel_height == 0);
    CHECK(t.breath_x == 0);
    CHECK(t.breath_vel_x == 0);
    CHECK(t.timer == 0);
    CHECK(t.mode == TORA_IDLE);
    CHECK(t.health == TORA_MAX_HEALTH);
    CHECK(t.attacks_done == 0);
    CHECK(t.breath_live == 0);
    CHECK(t.facing == -1);

    /* --- IDLE becomes PATROL_WALK on exactly update 60 --- */
    tora_init(&t, FX(100), FX(50));
    CHECK(t.mode == TORA_IDLE);
    for (int i = 0; i < 59; i++) {
        tora_update(&t, FX(200));
    }
    CHECK(t.mode == TORA_IDLE);
    CHECK(t.timer == 59);
    tora_update(&t, FX(200));
    CHECK(t.mode == TORA_PATROL_WALK);
    CHECK(t.timer == 0);

    /* --- Walking moves toward a target on each side --- */
    /* Target to the right */
    tora_init(&t, FX(100), FX(50));
    /* Wait until PATROL_WALK */
    for (int i = 0; i < TORA_IDLE_FRAMES; i++) {
        tora_update(&t, FX(200));
    }
    CHECK(t.mode == TORA_PATROL_WALK);
    fx_t before_x = t.pos_x;
    for (int i = 0; i < 10; i++) {
        tora_update(&t, FX(300));
    }
    CHECK(t.pos_x > before_x);

    /* Target to the left */
    tora_init(&t, FX(300), FX(50));
    for (int i = 0; i < TORA_IDLE_FRAMES; i++) {
        tora_update(&t, FX(200));
    }
    CHECK(t.mode == TORA_PATROL_WALK);
    before_x = t.pos_x;
    for (int i = 0; i < 10; i++) {
        tora_update(&t, FX(100));
    }
    CHECK(t.pos_x < before_x);

    /* --- A hit gives HURT and a second hit is ignored --- */
    tora_init(&t, FX(100), FX(50));
    /* Get to PATROL_WALK first, then hit during idle to test hit mechanics cleanly */
    tora_init(&t, FX(100), FX(50));
    CHECK(tora_take_hit(&t, 5)); /* Hit in IDLE is valid */
    CHECK(t.mode == TORA_HURT);
    CHECK(t.health == TORA_MAX_HEALTH - 5);
    CHECK(t.pos_height == 0);
    CHECK(t.breath_live == 0);

    /* Second hit during HURT should be ignored */
    CHECK(!tora_take_hit(&t, 5));
    CHECK(t.mode == TORA_HURT);

    /* --- HURT ends after 30 updates --- */
    for (int i = 0; i < 29; i++) {
        tora_update(&t, FX(200));
    }
    CHECK(t.mode == TORA_HURT);
    CHECK(t.timer == 29);
    tora_update(&t, FX(200));
    CHECK(t.mode == TORA_IDLE);

    /* --- Damage 255 gives DEFEATED with health 0 --- */
    tora_init(&t, FX(100), FX(50));
    CHECK(tora_take_hit(&t, 255));
    CHECK(t.mode == TORA_DEFEATED);
    CHECK(t.health == 0);

    /* Survives 1000 updates */
    for (int i = 0; i < 1000; i++) {
        tora_update(&t, FX(200));
    }
    CHECK(t.mode == TORA_DEFEATED);

    /* Ignores hits while DEFEATED */
    CHECK(!tora_take_hit(&t, 10));
    CHECK(!tora_take_hit(&t, 50));
    CHECK(t.health == 0);

    /* --- Walking turns around when the target changes side --- */
    tora_init(&t, FX(100), FX(50));
    for (int i = 0; i < TORA_IDLE_FRAMES; i++) tora_update(&t, FX(300));
    for (int i = 0; i < 10; i++) tora_update(&t, FX(300));
    CHECK(t.facing == 1);
    before_x = t.pos_x;
    for (int i = 0; i < 10; i++) tora_update(&t, FX(0));
    CHECK(t.facing == -1);
    CHECK(t.pos_x < before_x);

    /* --- First attack is a leap, landing after exactly 49 updates --- */
    tora_init(&t, FX(100), FX(50));
    for (int i = 0; i < TORA_IDLE_FRAMES + TORA_PATROL_FRAMES; i++) tora_update(&t, FX(300));
    CHECK(t.mode == TORA_LEAP_ATTACK);
    for (int i = 0; i < 48; i++) tora_update(&t, FX(300));
    CHECK(t.mode == TORA_LEAP_ATTACK);
    CHECK(t.pos_height > 0);
    tora_update(&t, FX(300));
    CHECK(t.mode == TORA_IDLE);
    CHECK(t.pos_height == 0);
    CHECK(t.attacks_done == 1);

    /* --- Second attack is ice breath --- */
    for (int i = 0; i < TORA_IDLE_FRAMES + TORA_PATROL_FRAMES; i++) tora_update(&t, FX(300));
    CHECK(t.mode == TORA_ICE_BREATH_PROJ);
    for (int i = 0; i < TORA_BREATH_SPAWN_FRAME - 1; i++) {
        tora_update(&t, FX(300));
        CHECK(!t.breath_live);
    }
    tora_update(&t, FX(300));
    CHECK(t.breath_live);
    before_x = t.breath_x;
    tora_update(&t, FX(300));
    CHECK(t.breath_x == before_x + t.facing * TORA_BREATH_SPEED);
    while (t.mode == TORA_ICE_BREATH_PROJ) tora_update(&t, FX(300));
    CHECK(t.mode == TORA_IDLE);
    CHECK(!t.breath_live);
    CHECK(t.attacks_done == 2);

    /* --- A hit in mid-leap puts height at 0 --- */
    tora_init(&t, FX(100), FX(50));
    for (int i = 0; i < TORA_IDLE_FRAMES + TORA_PATROL_FRAMES + 10; i++) tora_update(&t, FX(300));
    CHECK(t.pos_height > 0);
    CHECK(tora_take_hit(&t, 1));
    CHECK(t.pos_height == 0);

    /* --- Walk and leap toward a target outside the arena stop at the edge --- */
    tora_init(&t, FX(100), FX(50));
    tora_set_arena(&t, FX(80), FX(120));
    for (int i = 0; i < TORA_IDLE_FRAMES + TORA_PATROL_FRAMES - 1; i++) tora_update(&t, FX(300));
    CHECK(t.mode == TORA_PATROL_WALK);
    CHECK(t.pos_x == FX(120));
    tora_update(&t, FX(300));
    CHECK(t.mode == TORA_LEAP_ATTACK);
    while (t.mode == TORA_LEAP_ATTACK) {
        tora_update(&t, FX(300));
        CHECK(t.pos_x <= FX(120));
    }
    CHECK(t.pos_x == FX(120));

    tora_init(&t, FX(100), FX(50));
    tora_set_arena(&t, FX(80), FX(120));
    for (int i = 0; i < TORA_IDLE_FRAMES + TORA_PATROL_FRAMES - 1; i++) tora_update(&t, FX(0));
    CHECK(t.pos_x == FX(80));

    return 0;
}
