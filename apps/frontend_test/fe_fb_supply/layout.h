#ifndef FE_FB_SUPPLY_LAYOUT_H
#define FE_FB_SUPPLY_LAYOUT_H

#define FB_PAIRS_PER_LAP 16
/* An odd number of cache lines separates targets, including in full64. */
#define FB_SLOT_BYTES 192

/* Name, A entry offset, B entry offset, instructions per stream including b. */
#define FB_LAYOUTS(X)          \
    X(g11,    20, 20,  3)     \
    X(g12,    20, 24,  3)     \
    X(g21,    24, 20,  3)     \
    X(g22,    24, 24,  3)     \
    X(fit16,  16, 16,  3)     \
    X(full64,  0,  0, 16)

#endif
