/*
 * FMLA-only vector throughput.
 *
 * FMLA reads its destination as the accumulator, so a destination is
 * revisited every 12 instructions.  That spacing usually hides a typical FMA
 * latency, but this body is not dependency-free.
 */
#include "common.h"

#define FMLA_ONLY \
    ".rept 4\n\t" \
    "fmla v0.4s, v30.4s, v31.4s\n\t" \
    "fmla v1.4s, v30.4s, v31.4s\n\t" \
    "fmla v2.4s, v30.4s, v31.4s\n\t" \
    "fmla v3.4s, v30.4s, v31.4s\n\t" \
    "fmla v4.4s, v30.4s, v31.4s\n\t" \
    "fmla v5.4s, v30.4s, v31.4s\n\t" \
    "fmla v6.4s, v30.4s, v31.4s\n\t" \
    "fmla v7.4s, v30.4s, v31.4s\n\t" \
    "fmla v16.4s, v30.4s, v31.4s\n\t" \
    "fmla v17.4s, v30.4s, v31.4s\n\t" \
    "fmla v18.4s, v30.4s, v31.4s\n\t" \
    "fmla v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define FMLA_OPS 48
#define FMLA_INSNS (FMLA_OPS + 2)

static uint64_t __attribute__((noinline))
fmla_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        FMLA_ONLY
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        "fmov %w[out], s0\n\t"
        : [out] "=r"(result)
        : [iters] "r"(iters)
        : FP_MIX_CLOBBERS);

    return result;
}

int main(void)
{
    bench_banner("fmla");
    printf("mix=fmla ops/iteration=%u insns/iteration=%u\n",
           FMLA_OPS, FMLA_INSNS);
    bench_run(fmla_bench);
    return 0;
}
