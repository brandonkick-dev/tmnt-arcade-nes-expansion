#ifndef TMNT_SNOW_HOLES_H
#define TMNT_SNOW_HOLES_H

#include <stdbool.h>
#include <stdint.h>

/* SNOWY CENTRAL PARK's snow-covered holes (Bolt 04 Task 4.22): where they are, and which have lost their snow. A hole is
 * two blocks of the floor's map wide; its trigger is the arcade's own open manhole, put there by the glue as the camera
 * comes to it. */

#define SNOW_HOLES          5
#define SNOW_HOLE_PHASE     1    /* every hole's left column is this past a multiple of 4: the floor repeats every 4 */
/* a trigger is there only while a turtle is this near its hole (pixels across, and in depth): the game's objects are few,
 * and one it need not have shifts its enemies' ways */
#define SNOW_HOLE_REACH_X   32
#define SNOW_HOLE_REACH_Y   10
/* a floor row's depth (the turtles' y, larger further back) */
#define SNOW_HOLE_DEPTH(row)    ((row) == 1 ? 49 : 81)

typedef struct {
    uint8_t col, row;            /* its left block: the map's column, and floor row 1 or 2 */
} snow_hole;

typedef struct {
    uint8_t open;                /* a bit a hole */
} snow_holes;

extern const snow_hole snow_hole_places[SNOW_HOLES];

void snow_holes_reset(snow_holes *s);
int snow_hole_centre(unsigned hole);                     /* its middle, pixels from the map's left */
bool snow_hole_near(unsigned hole, int x, int depth);    /* whether one at the map's x and that depth is near it */
bool snow_holes_open(snow_holes *s, unsigned hole);      /* its snow goes; true the first time */

#endif /* TMNT_SNOW_HOLES_H */
