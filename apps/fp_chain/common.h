#ifndef FP_CHAIN_COMMON_H
#define FP_CHAIN_COMMON_H

#include <bench.h>

/*
 * Shared operand setup for the FMA dependence-chain tests.
 *
 * v0..v23 = 8.0, v24 = 8.0, v25 = 2.0, v26 = -2.0.  Every product is a power
 * of two and every update is exact, so all values stay in {8.0, -8.0}.  The
 * dependent chains therefore measure FMA latency only: they never overflow
 * and never produce a NaN or a denormal.
 */
#define FP_CHAIN_SETUP \
    "fmov v0.4s, #8.0\n\t" \
    "fmov v1.4s, #8.0\n\t" \
    "fmov v2.4s, #8.0\n\t" \
    "fmov v3.4s, #8.0\n\t" \
    "fmov v4.4s, #8.0\n\t" \
    "fmov v5.4s, #8.0\n\t" \
    "fmov v6.4s, #8.0\n\t" \
    "fmov v7.4s, #8.0\n\t" \
    "fmov v16.4s, #8.0\n\t" \
    "fmov v17.4s, #8.0\n\t" \
    "fmov v18.4s, #8.0\n\t" \
    "fmov v19.4s, #8.0\n\t" \
    "fmov v20.4s, #8.0\n\t" \
    "fmov v21.4s, #8.0\n\t" \
    "fmov v22.4s, #8.0\n\t" \
    "fmov v23.4s, #8.0\n\t" \
    "fmov v24.4s, #8.0\n\t" \
    "fmov v25.4s, #2.0\n\t" \
    "fmov v26.4s, #-2.0\n\t"

/*
 * Loop counter and every register touched by the setup and the bodies.  The
 * bodies are pure register chains: no memory operand and no flags input.
 */
#define FP_CHAIN_CLOBBERS \
    "x9", \
    "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", \
    "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", \
    "v24", "v25", "v26", \
    "cc", "memory"

#endif /* FP_CHAIN_COMMON_H */
