#include <stdio.h>
#include "entities/fixed.h"

#define CHECK(c) \
    do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void) {
    /* FX macro and fx_whole */
    CHECK(FX(3) == 768);
    CHECK(fx_whole(FX(3) + 255) == 3);
    CHECK(FX(-2) == -512);

    /* fx_clamp — below, inside, above */
    CHECK(fx_clamp(FX(0) - 1, FX(0), FX(10)) == FX(0));
    CHECK(fx_clamp(FX(5), FX(0), FX(10)) == FX(5));
    CHECK(fx_clamp(FX(10) + 1, FX(0), FX(10)) == FX(10));

    /* fx_toward_zero */
    CHECK(fx_toward_zero(10, 16) == 0);
    CHECK(fx_toward_zero(-40, 16) == -24);
    CHECK(fx_toward_zero(0, 16) == 0);

    return 0;
}
