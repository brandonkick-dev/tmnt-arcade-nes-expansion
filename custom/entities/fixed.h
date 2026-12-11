#ifndef TMNT_FIXED_H
#define TMNT_FIXED_H

#include <stdint.h>

typedef int32_t fx_t; /* 24.8 fixed point */

#define FX(whole) ((fx_t)((whole) * 256))

static inline int32_t fx_whole(fx_t v) { return v >> 8; }

static inline fx_t fx_clamp(fx_t v, fx_t lo, fx_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline fx_t fx_toward_zero(fx_t v, fx_t step) {
    if (step <= 0) return v;
    if (v > 0) {
        if (v <= step) return 0;
        return v - step;
    }
    if (v < 0) {
        if (v >= -step) return 0;
        return v + step;
    }
    return 0;
}

#endif /* TMNT_FIXED_H */
