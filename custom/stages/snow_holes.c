#include "snow_holes.h"

const snow_hole snow_hole_places[SNOW_HOLES] = {
    { 9, 2 }, { 17, 1 }, { 25, 2 }, { 33, 1 }, { 41, 2 },
};

void snow_holes_reset(snow_holes *s)
{
    s->open = 0;
}

int snow_hole_centre(unsigned hole)
{
    return (snow_hole_places[hole].col + 1) * 32;
}

bool snow_hole_near(unsigned hole, int x, int depth)
{
    if (hole >= SNOW_HOLES)
        return false;
    const int across = x - snow_hole_centre(hole), back = depth - SNOW_HOLE_DEPTH(snow_hole_places[hole].row);

    return across > -SNOW_HOLE_REACH_X && across < SNOW_HOLE_REACH_X
        && back > -SNOW_HOLE_REACH_Y && back < SNOW_HOLE_REACH_Y;
}

bool snow_holes_open(snow_holes *s, unsigned hole)
{
    if (hole >= SNOW_HOLES || (s->open & 1u << hole))
        return false;
    s->open |= (uint8_t)(1u << hole);
    return true;
}
