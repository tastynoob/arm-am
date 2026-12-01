#ifndef POSTINDEX_COMMON_H
#define POSTINDEX_COMMON_H

#include <bench.h>

/*
 * Shared addressing setup for the post-index tests.
 *
 * The four-stream bodies use four independent cursors at 512-byte spacing
 * inside the 8 KiB bench_buffer; the single-stream bodies only use x1.
 */
#define POST_SETUP1 \
    "mov x1, %[base]\n\t"

#define POST_SETUP4 \
    "mov x1, %[base]\n\t" \
    "add x2, %[base], #512\n\t" \
    "add x3, %[base], #1024\n\t" \
    "add x4, %[base], #1536\n\t"

/* Keep the loaded values live; the result is discarded by bench_run(). */
#define POST_SINK \
    "add %[out], x5, x8\n\t"

/*
 * x1..x4 are the stream cursors, x5..x8 and x10..x13 are load destinations,
 * and x9 is the loop counter.  x13 is written by LDP_POST4.
 */
#define POST_CLOBBERS \
    "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", \
    "x9", "x10", "x11", "x12", "x13", \
    "cc", "memory"

#endif /* POSTINDEX_COMMON_H */
