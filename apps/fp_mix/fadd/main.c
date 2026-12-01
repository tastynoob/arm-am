/*
 * FADD-only vector throughput.
 *
 * The 12 instructions of each block write distinct destinations; the four
 * repetitions reuse them, so only WAW is created.  The two sources are
 * constant, so the body measures FADD issue throughput.
 */
#include "common.h"

#define FADD_ONLY \
    ".rept 4\n\t" \
    "fadd v0.4s, v30.4s, v31.4s\n\t" \
    "fadd v1.4s, v30.4s, v31.4s\n\t" \
    "fadd v2.4s, v30.4s, v31.4s\n\t" \
    "fadd v3.4s, v30.4s, v31.4s\n\t" \
    "fadd v4.4s, v30.4s, v31.4s\n\t" \
    "fadd v5.4s, v30.4s, v31.4s\n\t" \
    "fadd v6.4s, v30.4s, v31.4s\n\t" \
    "fadd v7.4s, v30.4s, v31.4s\n\t" \
    "fadd v16.4s, v30.4s, v31.4s\n\t" \
    "fadd v17.4s, v30.4s, v31.4s\n\t" \
    "fadd v18.4s, v30.4s, v31.4s\n\t" \
    "fadd v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define FADD_OPS 48
#define FADD_INSNS (FADD_OPS + 2)

static uint64_t __attribute__((noinline))
fadd_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        FADD_ONLY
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
    bench_banner("fadd");
    printf("mix=fadd ops/iteration=%u insns/iteration=%u\n",
           FADD_OPS, FADD_INSNS);
    bench_run(fadd_bench);
    return 0;
}
