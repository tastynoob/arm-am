/*
 * FMUL-only vector throughput.
 *
 * The 12 instructions of each block write distinct destinations; the four
 * repetitions reuse them, so only WAW is created.  The two sources are
 * constant, so the body measures FMUL issue throughput.
 */
#include "common.h"

#define FMUL_ONLY \
    ".rept 4\n\t" \
    "fmul v0.4s, v30.4s, v31.4s\n\t" \
    "fmul v1.4s, v30.4s, v31.4s\n\t" \
    "fmul v2.4s, v30.4s, v31.4s\n\t" \
    "fmul v3.4s, v30.4s, v31.4s\n\t" \
    "fmul v4.4s, v30.4s, v31.4s\n\t" \
    "fmul v5.4s, v30.4s, v31.4s\n\t" \
    "fmul v6.4s, v30.4s, v31.4s\n\t" \
    "fmul v7.4s, v30.4s, v31.4s\n\t" \
    "fmul v16.4s, v30.4s, v31.4s\n\t" \
    "fmul v17.4s, v30.4s, v31.4s\n\t" \
    "fmul v18.4s, v30.4s, v31.4s\n\t" \
    "fmul v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define FMUL_OPS 48
#define FMUL_INSNS (FMUL_OPS + 2)

static uint64_t __attribute__((noinline))
fmul_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        FMUL_ONLY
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
    bench_banner("fmul");
    printf("mix=fmul ops/iteration=%u insns/iteration=%u\n",
           FMUL_OPS, FMUL_INSNS);
    bench_run(fmul_bench);
    return 0;
}
