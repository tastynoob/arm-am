/*
 * Single-stream post-index load.
 *
 * 32 LDRs use the post-index form: each load writes back x1 += 8, so the next
 * load's address depends on the previous writeback.  This is the one-stream
 * post-index baseline.
 */
#include "common.h"

#define POST1 \
    ".rept 8\n\t" \
    "ldr x5, [x1], #8\n\t" \
    "ldr x6, [x1], #8\n\t" \
    "ldr x7, [x1], #8\n\t" \
    "ldr x8, [x1], #8\n\t" \
    ".endr\n\t"

#define POST1_LOADS 32
#define POST1_INSNS (POST1_LOADS + 3)

static uint64_t __attribute__((noinline))
post1_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP1
        POST1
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
    bench_banner("post1");
    bench_warm_buffer();
    printf("post=yes streams=1 form=ldr loads/iteration=%u "
           "insns/iteration=%u\n", POST1_LOADS, POST1_INSNS);
    bench_run(post1_bench);
    return 0;
}
