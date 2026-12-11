/* Test for custom_stage_start / custom_stage_stop / custom_stage_current.

   Rules:
   - NULL at first
   - start(101) gives id 101
   - stop gives NULL
   - start(101) then start(7) gives NULL
   - start(102) gives id 102
*/

#include <stdio.h>
#include <string.h>
#include "custom_stage.h"

static int failed = 0;

static void check(int cond, const char *msg) {
    if (!cond) {
        printf("FAIL: %s\n", msg);
        failed++;
    }
}

int main(void) {
    /* 1. NULL at first. */
    check(custom_stage_current() == NULL, "NULL at first");

    /* 2. start(101) gives id 101. */
    custom_stage_start(101);
    const custom_stage_def *cur = custom_stage_current();
    check(cur != NULL, "start(101): non-NULL");
    check(cur != NULL && cur->custom_id == 101, "start(101): id 101");

    /* 3. stop gives NULL. */
    custom_stage_stop();
    check(custom_stage_current() == NULL, "stop gives NULL");

    /* 4. start(101) then start(7) gives NULL. */
    custom_stage_start(101);
    custom_stage_start(7); /* 7 is not in the registry */
    check(custom_stage_current() == NULL, "start(101) then start(7) gives NULL");

    /* 5. start(102) gives id 102. */
    custom_stage_start(102);
    cur = custom_stage_current();
    check(cur != NULL, "start(102): non-NULL");
    check(cur != NULL && cur->custom_id == 102, "start(102): id 102");

    custom_stage_stop();

    if (failed) {
        printf("%d assertion(s) failed!\n", failed);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
