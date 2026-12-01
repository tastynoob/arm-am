/*
 * Four-stream post-index scalar load.
 *
 * Four independent cursors x1..x4 at 512-byte spacing each feed eight
 * post-index LDRs.  The streams are independent, so the load rate is not
 * limited by a single serial address chain.
 */
#include "common.h"

#define LDR_POST4 \
    ".rept 8\n\t" \
    "ldr x5, [x1], #8\n\t" \
    "ldr x6, [x2], #8\n\t" \
    "ldr x7, [x3], #8\n\t" \
    "ldr x8, [x4], #8\n\t" \
    ".endr\n\t"

#define POST4_LOADS 32
#define POST4_INSNS (POST4_LOADS + 6)

static uint64_t __attribute__((noinline))
post4_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP4
        LDR_POST4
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
    bench_banner("post4");
    bench_warm_buffer();
    printf("post=yes streams=4 form=ldr loads/iteration=%u "
           "insns/iteration=%u\n", POST4_LOADS, POST4_INSNS);
    bench_run(post4_bench);
    return 0;
}
