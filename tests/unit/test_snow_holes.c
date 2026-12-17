/* Tests for the Snow Park's holes. Exits non-zero on any failure. */
#include <stdio.h>
#include "snow_holes.h"
#include "stage_map.h"

static int failed = 0;

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

int main(void)
{
    snow_holes s;

    for (unsigned n = 0; n < SNOW_HOLES; n++) {
        CHECK(snow_hole_places[n].col % 4 == SNOW_HOLE_PHASE);
        CHECK(snow_hole_places[n].row == 1 || snow_hole_places[n].row == 2);
        CHECK(snow_hole_places[n].col + 1 < STAGE_CORRIDOR_WALL_COL);
        CHECK(n == 0 || snow_hole_places[n].col > snow_hole_places[n - 1].col);
    }
    CHECK(snow_hole_centre(0) == 320);

    snow_holes_reset(&s);
    CHECK(snow_hole_near(0, 320, 81));                         /* hole 0: row 2 */
    CHECK(snow_hole_near(0, 320 - 31, 81 - 9));
    CHECK(!snow_hole_near(0, 320 - 32, 81));
    CHECK(!snow_hole_near(0, 320 + 32, 81));
    CHECK(!snow_hole_near(0, 320, 49));                        /* the other row */
    CHECK(snow_hole_near(1, 576, 49));
    CHECK(!snow_hole_near(SNOW_HOLES, 576, 49));

    CHECK(snow_holes_open(&s, 1));
    CHECK(!snow_holes_open(&s, 1));                            /* it stays open */
    CHECK(s.open == 2);
    CHECK(!snow_holes_open(&s, SNOW_HOLES));
    snow_holes_reset(&s);
    CHECK(s.open == 0);

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
