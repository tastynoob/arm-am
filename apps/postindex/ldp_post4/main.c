/*
 * Four-stream post-index pair load.
 *
 * Four independent cursors x1..x4 each feed eight LDPs.  Each LDP reads 16
 * bytes (two words) but the post-index advances the cursor by only 8 bytes, so
 * consecutive pairs overlap by one word; this is the original case's
 * addressing, not a straight 16-byte stride.
 */
#include "common.h"

#define LDP_POST4 \
    ".rept 8\n\t" \
    "ldp x13,x5, [x1], #8\n\t" \
    "ldp x10,x6, [x2], #8\n\t" \
    "ldp x11,x7, [x3], #8\n\t" \
    "ldp x12,x8, [x4], #8\n\t" \
    ".endr\n\t"

#define LDP_POST4_LOADS 32
#define LDP_POST4_INSNS (LDP_POST4_LOADS + 6)

static uint64_t __attribute__((noinline))
ldp_post4_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP4
        LDP_POST4
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        POST_SINK
        : [out] "=r"(result)
        : [iters] "r"(iters), [base] "r"(bench_buffer)
        : POST_CLOBBERS);

    return result;
}

int main(void)
{
    bench_banner("ldp_post4");
    bench_warm_buffer();
    printf("post=yes streams=4 form=ldp loads/iteration=%u "
           "insns/iteration=%u\n", LDP_POST4_LOADS, LDP_POST4_INSNS);
    bench_run(ldp_post4_bench);
    return 0;
}
