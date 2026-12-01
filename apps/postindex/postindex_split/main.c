/*
 * Combined post-index load body (the ported case).
 *
 * One iteration runs the four-stream scalar post-index body, resets the four
 * cursors, then runs the four-stream pair post-index body.  The pointer reset
 * belongs to the measured loop, as in the original case.
 */
#include "common.h"

#define LDR_POST4 \
    ".rept 8\n\t" \
    "ldr x5, [x1], #8\n\t" \
    "ldr x6, [x2], #8\n\t" \
    "ldr x7, [x3], #8\n\t" \
    "ldr x8, [x4], #8\n\t" \
    ".endr\n\t"

#define LDP_POST4 \
    ".rept 8\n\t" \
    "ldp x13,x5, [x1], #8\n\t" \
    "ldp x10,x6, [x2], #8\n\t" \
    "ldp x11,x7, [x3], #8\n\t" \
    "ldp x12,x8, [x4], #8\n\t" \
    ".endr\n\t"

#define SPLIT_LOADS 64
#define SPLIT_INSNS (SPLIT_LOADS + 10)

static uint64_t __attribute__((noinline))
postindex_split_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP4
        LDR_POST4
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
    bench_banner("postindex_split");
    bench_warm_buffer();
    printf("post=yes streams=4 form=ldr+ldp loads/iteration=%u "
           "insns/iteration=%u\n", SPLIT_LOADS, SPLIT_INSNS);
    bench_run(postindex_split_bench);
    return 0;
}
