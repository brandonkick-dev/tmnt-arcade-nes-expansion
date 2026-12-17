#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include "stage_registry.h"

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int test_hosts(void) {
    const custom_stage_def one_area = { .host_stage = 0 };

    CHECK(stage_registry_hosts(&one_area, 0));
    CHECK(!stage_registry_hosts(&one_area, 1));    /* (no second area) */
    CHECK(stage_registry_hosts(stage_registry_find(CUSTOM_STAGE_SNOW_PARK), 0));
    CHECK(stage_registry_hosts(stage_registry_find(CUSTOM_STAGE_DOJO), 0));
    CHECK(!stage_registry_hosts(stage_registry_find(CUSTOM_STAGE_DOJO), 1));
    return 0;
}

static int test_hosts_null(void) {
    CHECK(!stage_registry_hosts(NULL, 0));
    return 0;
}

int main(void) {
    CHECK(test_hosts() == 0);
    CHECK(test_hosts_null() == 0);

    /* count is 2 */
    CHECK(stage_registry_count() == 2);

    /* find(101) and find(102) return matching ids */
    const custom_stage_def *s;

    s = stage_registry_find(CUSTOM_STAGE_SNOW_PARK);
    CHECK(s != NULL);
    CHECK(s->custom_id == CUSTOM_STAGE_SNOW_PARK);
    CHECK(s->host_stage == 0);  /* the burning building */
    CHECK(s->camera_min_x == FX(0));
    CHECK(s->camera_max_x == FX(1568));
    CHECK(s->floor_top_y == FX(24));
    CHECK(s->floor_bottom_y == FX(104));
    CHECK(s->title != NULL);

    s = stage_registry_find(CUSTOM_STAGE_DOJO);
    CHECK(s != NULL);
    CHECK(s->custom_id == CUSTOM_STAGE_DOJO);
    CHECK(s->host_stage == 0);  /* the burning building */
    CHECK(s->camera_min_x == FX(0));
    CHECK(s->camera_max_x == FX(1568));
    CHECK(s->floor_top_y == FX(24));
    CHECK(s->floor_bottom_y == FX(104));
    CHECK(s->title != NULL);

    /* find(0), find(100), find(255) return NULL */
    CHECK(stage_registry_find(0) == NULL);
    CHECK(stage_registry_find(100) == NULL);
    CHECK(stage_registry_find(255) == NULL);

    /* both entries have host_stage <= 9, camera_min_x < camera_max_x, floor_top_y < floor_bottom_y */
    uint8_t ids[] = { (uint8_t)CUSTOM_STAGE_SNOW_PARK, (uint8_t)CUSTOM_STAGE_DOJO };
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        const custom_stage_def *e = stage_registry_find(ids[i]);
        CHECK(e != NULL);
        CHECK(e->host_stage <= 9);
        CHECK(e->camera_min_x < e->camera_max_x);
        CHECK(e->floor_top_y < e->floor_bottom_y);
    }

    return 0;
}
