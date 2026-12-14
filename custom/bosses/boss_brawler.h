#ifndef TMNT_BOSS_BRAWLER_H
#define TMNT_BOSS_BRAWLER_H

#include <stdbool.h>
#include <stdint.h>
#include "entities/fixed.h"

/* The dojo stage's boss (SPIKE_04_BOSSES.md): he walks up to his target, across and in depth, and strikes close up.
 * From further off on his target's row he charges to the wall, and cannot be hit while he does. */

typedef enum { BRAWLER_IDLE, BRAWLER_WALK, BRAWLER_STRIKE, BRAWLER_CHARGE, BRAWLER_HURT,
               BRAWLER_DEFEATED } brawler_mode;

#define BRAWLER_MAX_HEALTH      56
#define BRAWLER_IDLE_FRAMES     45
#define BRAWLER_STRIKE_FRAMES   30
#define BRAWLER_STRIKE_FROM     10        /* live: STRIKE_FROM <= timer < STRIKE_UNTIL */
#define BRAWLER_STRIKE_UNTIL    20
#define BRAWLER_STRIKE_WAIT     40        /* frames after a strike before the next */
#define BRAWLER_HURT_FRAMES     30
#define BRAWLER_HITS_BACK       3         /* every third hit is answered with a blow that cannot be interrupted */
#define BRAWLER_WALK_X          0x140
#define BRAWLER_WALK_Y          0xA0
#define BRAWLER_REACH_X         FX(50)
#define BRAWLER_REACH_Y         FX(8)
#define BRAWLER_CHARGE_WINDUP   30        /* he gets ready, standing */
#define BRAWLER_CHARGE_SPEED    0x380
#define BRAWLER_CHARGE_DRIFT    0x200     /* in depth, toward the target */
#define BRAWLER_DRIFT_FROM      FX(3)     /* nearer than this in depth, no drift */
#define BRAWLER_CHARGE_WAIT     60        /* frames before the first charge, and after each */

typedef struct {
    fx_t pos_x, pos_y;                  /* pos_y is depth on the floor */
    fx_t min_x, max_x, min_y, max_y;
    uint16_t timer, strike_wait;        /* timer: frames spent in the current mode */
    uint16_t charge_wait;
    uint8_t mode, health, hits_taken, strike_back;
    int8_t facing;                      /* -1 left, +1 right */
} boss_brawler;

void brawler_init(boss_brawler *b, fx_t x, fx_t y);   /* IDLE, full health, facing -1, counters 0 but charge_wait
                                                         (CHARGE_WAIT), arena INT32_MIN..MAX */
/* Set the arena right after init: in the default one a charge has no wall to end at */
void brawler_set_arena(boss_brawler *b, fx_t min_x, fx_t max_x, fx_t min_y, fx_t max_y);
void brawler_update(boss_brawler *b, fx_t target_x, fx_t target_y);   /* one frame */
bool brawler_take_hit(boss_brawler *b, uint8_t damage);    /* false if ignored */
bool brawler_strike_live(const boss_brawler *b);
bool brawler_charge_live(const boss_brawler *b);

#endif /* TMNT_BOSS_BRAWLER_H */
