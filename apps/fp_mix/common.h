#ifndef FP_MIX_COMMON_H
#define FP_MIX_COMMON_H

#include <bench.h>

/*
 * Shared operand setup for the FP class-mix throughput tests.
 *
 * v30 = 1.0 and v31 = 0.5 are constant sources.  The 12 destinations are
 * cleared once for the FMLA forms, which read their destination as the
 * accumulator; FADD and FMUL overwrite it.
 */
#define FP_MIX_SETUP \
    "fmov v30.4s, #1.0\n\t" \
    "fmov v31.4s, #0.5\n\t" \
    "movi v0.4s, #0\n\t" \
    "movi v1.4s, #0\n\t" \
    "movi v2.4s, #0\n\t" \
    "movi v3.4s, #0\n\t" \
    "movi v4.4s, #0\n\t" \
    "movi v5.4s, #0\n\t" \
    "movi v6.4s, #0\n\t" \
    "movi v7.4s, #0\n\t" \
    "movi v16.4s, #0\n\t" \
    "movi v17.4s, #0\n\t" \
    "movi v18.4s, #0\n\t" \
    "movi v19.4s, #0\n\t"

/* Loop counter plus every register the setup and the bodies touch. */
#define FP_MIX_CLOBBERS \
    "x9", \
    "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", \
    "v16", "v17", "v18", "v19", \
    "v30", "v31", \
    "cc", "memory"

#endif /* FP_MIX_COMMON_H */
